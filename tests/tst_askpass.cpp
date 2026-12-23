// The password box, on Qt's offscreen display: it says in plain words whose
// password it wants, masks what is typed, and hands back the password only
// on OK.
#include "core/translations.h"
#include "gui/askpassdialog.h"
#include "gui/passwordchannel.h"
#include "gui/runpage.h"

#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <functional>
#include <thread>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace {
// askWindow on a thread of its own; its answer is read only once done()
// says it returned. Leaving scope first hangs up with hangUp, so a check
// that fails early never leaves the thread waiting or unjoined.
class Asking
{
public:
    Asking(const QString &path, std::function<void()> hangUp)
        : m_hangUp(std::move(hangUp)), m_thread([this, path] {
              m_asked = gw::askWindow(path, QStringLiteral("root"), &m_reply);
              m_done = true;
          })
    {
    }
    ~Asking()
    {
        if (!m_done)
            m_hangUp();
        (void)QTest::qWaitFor([this] { return m_done.load(); }, 5000);
        m_thread.join();
    }
    Asking(const Asking &) = delete;
    Asking &operator=(const Asking &) = delete;
    bool done() const { return m_done; }
    gw::Asked asked() const { return m_asked; }
    QByteArray reply() const { return m_done ? m_reply : QByteArray(); }

private:
    std::function<void()> m_hangUp;
    QByteArray m_reply;
    std::atomic<gw::Asked> m_asked{gw::Asked::NoChannel};
    std::atomic_bool m_done{false};
    std::thread m_thread; // last, so it starts once the rest exists
};

// Connects to path and, every gapMs (never, for 0), sends one byte; hangs
// up after forMs. It never shuts its sending side, so only a time limit
// ends the reader's wait.
class SlowClient
{
public:
    SlowClient(const QString &path, int gapMs, int forMs)
        : m_thread([path, gapMs, forMs] {
              const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
              sockaddr_un address{};
              address.sun_family = AF_UNIX;
              const QByteArray bytes = QFile::encodeName(path);
              std::memcpy(address.sun_path, bytes.constData(), std::min(size_t(bytes.size()), sizeof address.sun_path - 1));
              if (fd < 0 || ::connect(fd, reinterpret_cast<const sockaddr *>(&address), sizeof address) != 0) {
                  if (fd >= 0)
                      ::close(fd);
                  return;
              }
              for (int waited = 0; waited < forMs; waited += 100) {
                  std::this_thread::sleep_for(std::chrono::milliseconds(100));
                  if (gapMs > 0 && waited % gapMs == 0)
                      (void)::send(fd, "r", 1, MSG_NOSIGNAL);
              }
              ::close(fd);
          })
    {
    }
    ~SlowClient() { m_thread.join(); }
    SlowClient(const SlowClient &) = delete;
    SlowClient &operator=(const SlowClient &) = delete;

private:
    std::thread m_thread;
};
} // namespace

class TstAskpass : public QObject
{
    Q_OBJECT
private slots:
    static QString allText(const gw::AskpassDialog &d)
    {
        QStringList texts;
        for (auto *label : d.findChildren<QLabel *>())
            texts << label->text();
        return texts.join(QLatin1Char('\n'));
    }

    // sudo passes only whose password it wants, not its raw "[sudo]
    // password for root:" line (GRND-0046). Tumbleweed asks for root's.
    void namesRootsPasswordAsTheAdministrators()
    {
        gw::AskpassDialog d(QStringLiteral("root"));
        const QString text = allText(d);
        QVERIFY2(text.contains(QLatin1String("administrator password")), qPrintable(text));
        QVERIFY2(!text.contains(QLatin1String("[sudo]")), qPrintable(text));
        QCOMPARE(d.passwordField()->echoMode(), QLineEdit::Password);
    }

    // Leap 16 asks for the user's own.
    void namesAUsersPasswordAsTheirOwn()
    {
        gw::AskpassDialog d(QStringLiteral("tester"));
        const QString text = allText(d);
        QVERIFY2(text.contains(QLatin1String("your password")), qPrintable(text));
        QVERIFY2(text.contains(QLatin1String("tester")), qPrintable(text));
    }

    // A prompt that is not a bare name, such as PAM's own, is shown as it is.
    void showsAnyOtherPromptAsItIs()
    {
        gw::AskpassDialog d(QStringLiteral("Password for root: "));
        QVERIFY(allText(d).contains(QLatin1String("Password for root:")));
    }

    // GRND-0141: the prompt comes from sudo or PAM, so markup in it is shown
    // as text, never obeyed.
    void thePromptIsPlainText()
    {
        gw::AskpassDialog d(QStringLiteral("<b>Password</b> for root:"));
        QLabel *shown = nullptr;
        for (auto *label : d.findChildren<QLabel *>())
            if (label->text().contains(QLatin1String("<b>")))
                shown = label;
        QVERIFY(shown);
        QCOMPARE(shown->textFormat(), Qt::PlainText);
    }

    // GRND-0142: a password's bytes are zeroed where they lie.
    void wipeZeroesThePasswordInPlace()
    {
        QByteArray secret("s3cret\n");
        const char *at = secret.constData();
        gw::wipe(secret);
        QVERIFY(std::all_of(at, at + 7, [](char c) { return c == 0; }));
        QString typed = QString::fromLatin1("s3cret"); // owned, unlike a literal
        const QChar *chars = typed.constData();
        gw::wipe(typed);
        QVERIFY(std::all_of(chars, chars + 6, [](QChar c) { return c.isNull(); }));
    }

    void okReturnsWhatWasTyped()
    {
        gw::AskpassDialog d(QStringLiteral("[sudo] password for root: "));
        d.show();
        QTest::keyClicks(d.passwordField(), QStringLiteral("s3cret"));
        d.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok)->click();
        QCOMPARE(d.result(), int(QDialog::Accepted));
        QCOMPARE(d.password(), QStringLiteral("s3cret"));
    }

    void cancelRejects()
    {
        gw::AskpassDialog d(QStringLiteral("prompt"));
        d.show();
        d.setResult(QDialog::Accepted); // a new box reads Rejected before any press
        QSignalSpy finished(&d, &QDialog::finished);
        d.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Cancel)->click();
        QCOMPARE(finished.size(), 1);
        QCOMPARE(finished.first().first().toInt(), int(QDialog::Rejected));
        QCOMPARE(d.result(), int(QDialog::Rejected));
        QVERIFY(!d.isVisible());
    }

    // Qt has no words of its own for Afrikaans, so the box labels its own
    // buttons (GRND-0033). "OK" is also Afrikaans, so Cancel is the probe.
    void itsButtonsSpeakTheChosenLanguage()
    {
        QVERIFY(gw::loadLanguage(QStringLiteral("af")));
        gw::AskpassDialog d(QStringLiteral("prompt"));
        const QString cancel = d.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Cancel)->text();
        gw::loadLanguage(QStringLiteral("en"));
        QVERIFY2(cancel != QLatin1String("Cancel") && cancel != QLatin1String("&Cancel"), qPrintable(cancel));
    }

    // Askpass mode asks the window, which answers it (GRND-0102).
    void theWindowAnswersAskpassMode()
    {
        gw::PasswordChannel channel;
        QVERIFY(channel.listen());
        // The socket's folder is the user's alone.
        QCOMPARE(QFileInfo(QFileInfo(channel.path()).path()).permissions() & 0x0077, QFileDevice::Permissions());
        QString prompt;
        connect(&channel, &gw::PasswordChannel::asked, &channel, [&](const QString &p) {
            prompt = p;
            channel.reply(QStringLiteral("s3cret"));
        });

        Asking asking(channel.path(), [&] { channel.close(); });
        QTRY_COMPARE(prompt, QStringLiteral("root"));
        QTRY_VERIFY(asking.done());
        QCOMPARE(asking.asked(), gw::Asked::Answered);
        QCOMPARE(asking.reply(), QByteArray("s3cret\n"));
    }

    void refusedInTheWindowReadsAsCancel()
    {
        gw::PasswordChannel channel;
        QVERIFY(channel.listen());
        connect(&channel, &gw::PasswordChannel::asked, &channel, [&] { channel.refuse(); });
        Asking asking(channel.path(), [&] { channel.close(); });
        QTRY_VERIFY(asking.done());
        QCOMPARE(asking.asked(), gw::Asked::Cancelled);
    }

    // A second request before an answer replaces the first, which reads as
    // Cancel, so no askpass waits on a field that is gone.
    void aSecondRequestRefusesTheFirst()
    {
        gw::PasswordChannel channel;
        QVERIFY(channel.listen());
        int requests = 0;
        connect(&channel, &gw::PasswordChannel::asked, &channel, [&] { ++requests; });
        Asking one(channel.path(), [&] { channel.close(); });
        QTRY_COMPARE(requests, 1);
        Asking two(channel.path(), [&] { channel.close(); });
        QTRY_COMPARE(requests, 2);
        QTRY_VERIFY(one.done());
        QCOMPARE(one.asked(), gw::Asked::Cancelled);
        channel.reply(QStringLiteral("s3cret"));
        QTRY_VERIFY(two.done());
        QCOMPARE(two.reply(), QByteArray("s3cret\n"));
    }

    // The run page asks in a field of its own, not a box that pops up
    // (GRND-0108). The Worker stands in here as a shell that prints the
    // socket's name sudo would pass on.
    void theRunPageAsksInAFieldOfItsOwn()
    {
        gw::RunPage page;
        page.show();
        page.start(QStringLiteral("sh"),
                   {QStringLiteral("-c"), QStringLiteral("echo \"$GROUNDWORK_ASKPASS_SOCKET\"; sleep 10")}, {});
        auto *details = page.findChild<QPlainTextEdit *>();
        QTRY_VERIFY(!details->toPlainText().trimmed().isEmpty());
        const QString path = details->toPlainText().trimmed();

        Asking asking(path, [&] { page.refusePasswords(); });
        gw::AskpassDialog *form = nullptr;
        QTRY_VERIFY((form = page.findChild<gw::AskpassDialog *>()) && form->isVisible());
        QVERIFY(!form->isWindow());
        QVERIFY2(allText(*form).contains(QLatin1String("administrator password")), qPrintable(allText(*form)));
        QTest::keyClicks(form->passwordField(), QStringLiteral("s3cret"));
        QTest::keyClick(form->passwordField(), Qt::Key_Return);
        QTRY_VERIFY(asking.done());
        QCOMPARE(asking.asked(), gw::Asked::Answered);
        QCOMPARE(asking.reply(), QByteArray("s3cret\n"));
        QTRY_VERIFY(!page.findChild<gw::AskpassDialog *>());
    }

    // The run page's own Cancel reads as Cancel to sudo, takes the field
    // away, and the run goes on (GRND-0172).
    void cancelInTheRunPagesFieldRefusesThePassword()
    {
        gw::RunPage page;
        page.show();
        page.start(QStringLiteral("sh"),
                   {QStringLiteral("-c"), QStringLiteral("echo \"$GROUNDWORK_ASKPASS_SOCKET\"; sleep 10")}, {});
        auto *details = page.findChild<QPlainTextEdit *>();
        QTRY_VERIFY(!details->toPlainText().trimmed().isEmpty());
        Asking asking(details->toPlainText().trimmed(), [&] { page.refusePasswords(); });
        gw::AskpassDialog *form = nullptr;
        QTRY_VERIFY((form = page.findChild<gw::AskpassDialog *>()) && form->isVisible());
        form->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Cancel)->click();
        QTRY_VERIFY(asking.done());
        QCOMPARE(asking.asked(), gw::Asked::Cancelled);
        QTRY_VERIFY(!page.findChild<gw::AskpassDialog *>());
        QVERIFY(page.isRunning());
    }

    // A run that ends while the field waits takes the field away, and the
    // waiting askpass reads Cancel rather than waiting for ever (GRND-0172).
    void aRunEndingWhileThePasswordIsAskedRefusesIt()
    {
        QTemporaryDir dir;
        const QString stop = dir.filePath(QStringLiteral("stop"));
        gw::RunPage page;
        page.show();
        page.start(QStringLiteral("sh"),
                   {QStringLiteral("-c"),
                    QStringLiteral("echo \"$GROUNDWORK_ASKPASS_SOCKET\"; while [ ! -e \"$1\" ]; do sleep 0.05; done"),
                    QStringLiteral("sh"), stop},
                   {});
        auto *details = page.findChild<QPlainTextEdit *>();
        QTRY_VERIFY(!details->toPlainText().trimmed().isEmpty());
        Asking asking(details->toPlainText().trimmed(), [&] { page.refusePasswords(); });
        QTRY_VERIFY(page.findChild<gw::AskpassDialog *>());
        QVERIFY(QFile(stop).open(QIODevice::WriteOnly));
        QTRY_VERIFY(!page.isRunning());
        QTRY_VERIFY(!page.findChild<gw::AskpassDialog *>());
        QTRY_VERIFY(asking.done());
        QCOMPARE(asking.asked(), gw::Asked::Cancelled);
    }

    // A run that exits with an error is over, but did not end well (GRND-0177).
    void aRunExitingWithAnErrorDidNotEndOk()
    {
        gw::RunPage page;
        QSignalSpy finished(&page, &gw::RunPage::runFinished);
        page.start(QStringLiteral("sh"), {QStringLiteral("-c"), QStringLiteral("exit 3")}, {});
        QTRY_COMPARE(finished.size(), 1);
        QVERIFY(page.isComplete());
        QVERIFY(!page.endedOk());
    }

    // GRND-0127: the built program, run by sudo -A in askpass mode, prints
    // the window's answer and a newline for sudo, or nothing and exit 1 on
    // Cancel.
    void askpassModeHandsTheWindowsAnswerToSudo_data()
    {
        QTest::addColumn<bool>("answer");
        QTest::newRow("answered") << true;
        QTest::newRow("cancelled") << false;
    }
    void askpassModeHandsTheWindowsAnswerToSudo()
    {
        QFETCH(bool, answer);
        gw::PasswordChannel channel;
        QVERIFY(channel.listen());
        QString prompt;
        connect(&channel, &gw::PasswordChannel::asked, &channel, [&](const QString &p) {
            prompt = p;
            answer ? channel.reply(QStringLiteral("s3cret")) : channel.refuse();
        });
        QProcess askpass;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("GROUNDWORK_ASKPASS"), QStringLiteral("1"));
        env.insert(QString::fromLatin1(gw::kAskpassSocketVar), channel.path());
        env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        askpass.setProcessEnvironment(env);
        askpass.start(QStringLiteral(GROUNDWORK_BIN), {QStringLiteral("root")});
        QVERIFY(askpass.waitForStarted());
        QTRY_COMPARE_WITH_TIMEOUT(askpass.state(), QProcess::NotRunning, 20000);
        QCOMPARE(prompt, QStringLiteral("root"));
        QCOMPARE(askpass.exitStatus(), QProcess::NormalExit);
        QCOMPARE(askpass.exitCode(), answer ? 0 : 1);
        QCOMPARE(askpass.readAllStandardOutput(), answer ? QByteArray("s3cret\n") : QByteArray());
    }

    // GRND-0127: with no window to ask, askpass mode shows its own box, and
    // Cancel there returns 1.
    void askpassModesOwnBoxCancelReturnsOne()
    {
        const QByteArray old = qgetenv(gw::kAskpassSocketVar);
        qunsetenv(gw::kAskpassSocketVar);
        bool shown = false;
        QTimer poll;
        connect(&poll, &QTimer::timeout, this, [&] {
            if (auto *box = qobject_cast<gw::AskpassDialog *>(QApplication::activeModalWidget())) {
                shown = true;
                box->reject();
            }
        });
        poll.start(20);
        const int result = gw::runAskpass(QStringLiteral("root"));
        if (!old.isNull())
            qputenv(gw::kAskpassSocketVar, old);
        QVERIFY(shown);
        QCOMPARE(result, 1);
    }

    // With no window listening, askpass mode shows its own box, as before.
    void noWindowLeavesTheBoxToAskpass()
    {
        gw::PasswordChannel channel;
        QVERIFY(channel.listen());
        const QString path = channel.path();
        channel.close();
        QVERIFY(!QFileInfo::exists(QFileInfo(path).path()));
        QByteArray reply;
        QCOMPARE(gw::askWindow(path, QStringLiteral("root"), &reply), gw::Asked::NoChannel);
    }
    // GRND-0220 (V-203): a client that connects and sends nothing still lets
    // the window go on: the read gives up within two seconds.
    void aClientThatSendsNothingDoesNotHoldTheWindow()
    {
        gw::PasswordChannel channel;
        QVERIFY(channel.listen());
        bool asked = false;
        connect(&channel, &gw::PasswordChannel::asked, &channel, [&] { asked = true; });
        QElapsedTimer clock;
        clock.start();
        SlowClient client(channel.path(), 0, 6000);
        QTRY_VERIFY_WITH_TIMEOUT(asked, 8000);
        QVERIFY2(clock.elapsed() < 4000, qPrintable(QString::number(clock.elapsed())));
    }

    // GRND-0219 (V-062): a client sending a byte at a time, each inside the
    // per-read wait, still gets no more than two seconds of the window.
    void aSlowSenderDoesNotHoldTheWindow()
    {
        gw::PasswordChannel channel;
        QVERIFY(channel.listen());
        bool asked = false;
        connect(&channel, &gw::PasswordChannel::asked, &channel, [&] { asked = true; });
        QElapsedTimer clock;
        clock.start();
        SlowClient client(channel.path(), 500, 6000);
        QTRY_VERIFY_WITH_TIMEOUT(asked, 8000);
        QVERIFY2(clock.elapsed() < 4000, qPrintable(QString::number(clock.elapsed())));
    }
    // GRND-0219 (V-068): a run of one step shows a busy bar while it runs,
    // not 0 % throughout, and a full one when it ends.
    void aOneStepRunShowsBusyUntilItEnds()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString go = dir.filePath(QStringLiteral("go"));
        gw::RunPage page;
        QSignalSpy finished(&page, &gw::RunPage::runFinished);
        page.start(QStringLiteral("sh"),
                   {QStringLiteral("-c"), QStringLiteral("echo '@@STEP_BEGIN@@|one|1|1|One'; "
                                                         "while [ ! -e \"$1\" ]; do sleep 0.05; done; "
                                                         "echo '@@STEP_END@@|one|ok|'"),
                    QStringLiteral("sh"), go},
                   {{QStringLiteral("one"), QStringLiteral("One")}});
        QTRY_VERIFY(page.statusOf(QStringLiteral("one")).contains(QLatin1String("working")));
        auto *bar = page.findChild<QProgressBar *>();
        QVERIFY(bar);
        QCOMPARE(bar->maximum(), 0); // busy
        QVERIFY(QFile(go).open(QIODevice::WriteOnly));
        QTRY_COMPARE(finished.size(), 1);
        QVERIFY(bar->maximum() > 0);
        QCOMPARE(bar->value(), bar->maximum());
    }
};

QTEST_MAIN(TstAskpass)
#include "tst_askpass.moc"
