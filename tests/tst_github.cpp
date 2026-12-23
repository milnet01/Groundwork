// GRND-0065: the GitHub part, and the built program refusing a bad choices
// file, with a fake gh recording every command. These prove what Groundwork
// asks of gh, not what GitHub does (spec 7).
#include "core/filereader.h"
#include "core/realpath.h"
#include "fakesfirst.h"
#include "github/github.h"
#include "gui/githubpages.h"

#include <QDir>
#include <QClipboard>
#include <QDesktopServices>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

#include <unistd.h>
#include <QWizard>

namespace {

// Signs in by printing a code and waiting for the file FAKE_GH_CONTINUE, then
// answers from what the test set. No account, repository or token is real.
const QByteArray kGh = R"(#!/bin/sh
echo "gh $*" >> "$FAKE_LOG"
# With FAKE_MEET set, waits up to 3 s for the other question to start, and
# logs "met" when it did, so the test sees whether the two ran together.
meet() {
  [ -n "$FAKE_MEET" ] || return 0
  touch "$FAKE_MEET.$1"
  i=0
  while [ ! -f "$FAKE_MEET.$2" ] && [ $i -lt 30 ]; do sleep 0.1; i=$((i+1)); done
  [ -f "$FAKE_MEET.$2" ] && echo "met $1" >> "$FAKE_LOG"
}
case "$1 $2" in
  "auth status") [ -f "$FAKE_SIGNED_IN" ] && exit 0; exit 1;;
  "auth login")
    echo '! One-time code (ABCD-1234) copied to clipboard' >&2
    echo 'Open this URL to continue in your web browser: https://github.com/login/device' >&2
    i=0
    while [ ! -f "$FAKE_GH_CONTINUE" ] && [ $i -lt 100 ]; do sleep 0.1; i=$((i+1)); done
    [ -f "$FAKE_GH_CONTINUE" ] || exit 9
    if [ -n "$FAKE_LOGIN_FAILS" ]; then echo 'failed to authenticate: the code expired' >&2; exit 1; fi
    echo '! Authentication credentials saved in plain text' >&2
    touch "$FAKE_SIGNED_IN"
    exit 0;;
  "api user") meet user list; echo someone; exit 0;;
  "repo list") meet list user; if [ -n "$FAKE_LIST_FAILS" ]; then echo '[]'; exit 1; fi
    echo '[{"nameWithOwner":"someone/project","isPrivate":false,"isFork":false,"diskUsage":10}]'; exit 0;;
  "auth setup-git") exit 0;;
  "repo clone") mkdir "$4"; exit 0;;
esac
exit 0
)";

const QByteArray kRpm = R"(#!/bin/sh
echo "rpm $*" >> "$FAKE_LOG"
if [ -n "$FAKE_NO_GH" ]; then echo git; echo 'package gh is not installed'; exit 1; fi
echo git; echo gh
)";

const QByteArray kZypper = R"(#!/bin/sh
echo "zypper $*" >> "$FAKE_LOG"
exit 0
)";

const QByteArray kSudo = R"(#!/bin/sh
echo "sudo $*" >> "$FAKE_LOG"
case " $* " in *" -v "*) exit 0;; esac
while [ $# -gt 0 ]; do case "$1" in -n|-A) shift;; --) shift; break;; *) break;; esac; done
exec "$@"
)";

// What this program logged, kept by keepMessage while a test installs it.
QStringList g_messages;
void keepMessage(QtMsgType, const QMessageLogContext &, const QString &text) { g_messages << text; }

} // namespace

class TstGithub : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_dir;
    QString m_bin, m_log, m_state, m_savedPath;
    QProcessEnvironment m_env;

    void writeFile(const QString &path, const QByteArray &text, bool executable = false)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text);
        f.close();
        if (executable)
            QVERIFY(f.setPermissions(f.permissions() | QFile::ExeOwner));
    }
    QStringList calls() const
    {
        QFile log(m_log);
        if (!log.open(QIODevice::ReadOnly))
            return {};
        return QString::fromUtf8(log.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    }
    int worker(const QStringList &args, QByteArray *out = nullptr)
    {
        if (!gw_test::fakesFirst(m_bin, m_env.value(QStringLiteral("PATH")), {QStringLiteral("sudo")}))
            return -1;
        QProcess p;
        p.setProcessEnvironment(m_env);
        p.start(QStringLiteral(GROUNDWORK_BIN), QStringList{QStringLiteral("--worker")} + args);
        // A Worker that hangs or crashes is never read as exit 0.
        if (!p.waitForFinished(30000) || p.exitStatus() != QProcess::NormalExit) {
            p.kill();
            p.waitForFinished();
            return -1;
        }
        if (out)
            *out = p.readAllStandardOutput();
        return p.exitCode();
    }
    QString choices(const QString &folder, const QJsonArray &repos)
    {
        const QString path = m_dir->filePath(QStringLiteral("github-choices.json"));
        writeFile(path, QJsonDocument(QJsonObject{{"folder", folder}, {"repos", repos}}).toJson());
        return path;
    }
    // Every file under the test's folder but the fakes themselves.
    QByteArray everythingWritten() const
    {
        QByteArray all;
        QDirIterator it(m_dir->path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            if (path.startsWith(m_bin + QLatin1Char('/')))
                continue;
            QFile f(path);
            if (f.open(QIODevice::ReadOnly))
                all += f.readAll();
        }
        return all;
    }

public slots:
    // Stands in for the browser (GRND-0176).
    void openUrl(const QUrl &url) { m_opened = url; }

private:
    QUrl m_opened;


private slots:
    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        m_bin = m_dir->filePath(QStringLiteral("bin"));
        m_log = m_dir->filePath(QStringLiteral("calls.log"));
        m_state = m_dir->filePath(QStringLiteral("state"));
        writeFile(m_bin + QStringLiteral("/gh"), kGh, true);
        writeFile(m_bin + QStringLiteral("/rpm"), kRpm, true);
        writeFile(m_bin + QStringLiteral("/zypper"), kZypper, true);
        writeFile(m_bin + QStringLiteral("/sudo"), kSudo, true);
        writeFile(m_dir->filePath(QStringLiteral("root/etc/os-release")), "ID=opensuse-tumbleweed\n");
        m_env = QProcessEnvironment();
        m_env.insert(QStringLiteral("PATH"), m_bin + QStringLiteral(":/usr/bin:/bin"));
        m_env.insert(QStringLiteral("HOME"), m_dir->path());
        m_env.insert(QStringLiteral("GROUNDWORK_ROOT"), m_dir->filePath(QStringLiteral("root")));
        m_env.insert(QStringLiteral("XDG_STATE_HOME"), m_state);
        m_env.insert(QStringLiteral("FAKE_LOG"), m_log);
        m_env.insert(QStringLiteral("FAKE_SIGNED_IN"), m_dir->filePath(QStringLiteral("signed-in")));
        // The same for what this process starts itself.
        m_savedPath = qEnvironmentVariable("PATH");
        qputenv("PATH", m_env.value(QStringLiteral("PATH")).toUtf8());
        qputenv("FAKE_LOG", m_log.toUtf8());
        qputenv("XDG_STATE_HOME", m_state.toUtf8());
        qputenv("FAKE_SIGNED_IN", m_env.value(QStringLiteral("FAKE_SIGNED_IN")).toUtf8());
        qputenv("FAKE_GH_CONTINUE", m_dir->filePath(QStringLiteral("continue")).toUtf8());
        qunsetenv("FAKE_LOGIN_FAILS");
        qunsetenv("FAKE_NO_GH");
        qunsetenv("FAKE_LIST_FAILS");
        // This process runs gh itself, through the same PATH.
        QVERIFY(gw_test::fakesFirst(m_bin, m_env.value(QStringLiteral("PATH")), {QStringLiteral("sudo")}));
    }
    void cleanup() { qputenv("PATH", m_savedPath.toUtf8()); }

    // Spec 4.3's table.
    void theCodeIsFound_data()
    {
        QTest::addColumn<QByteArray>("input");
        QTest::addColumn<QString>("expected");
        QTest::newRow("clipboard") << QByteArray("! One-time code (ABCD-1234) copied to clipboard") << "ABCD-1234";
        QTest::newRow("no clipboard") << QByteArray("First copy your one-time code: WXYZ-9876") << "WXYZ-9876";
        QTest::newRow("the address") << QByteArray("Open this URL to continue in your web browser: https://github.com/login/device") << "";
    }
    void theCodeIsFound()
    {
        QFETCH(QByteArray, input);
        QFETCH(QString, expected);
        QCOMPARE(gw::oneTimeCode(input), expected);
    }

    void signingInIsAsTheSpecSays()
    {
        QCOMPARE(gw::signInArguments(), QStringList({"auth", "login", "--hostname", "github.com", "--git-protocol", "https", "--web"}));
    }

    // What gh said is shown without the code and the address.
    void signInWordsLeaveOutTheCode()
    {
        const QString words = gw::signInWords("! One-time code (ABCD-1234) copied to clipboard\n"
                                              "Open this URL to continue in your web browser: https://github.com/login/device\n"
                                              "failed to authenticate: the code expired\n");
        QCOMPARE(words, QStringLiteral("failed to authenticate: the code expired"));
    }

    // GRND-0115: gh's marks render as boxes in some fonts, and its clipboard
    // failure is untrue next to Groundwork's own Copy button.
    void signInWordsLeaveOutMarksAndTheClipboard()
    {
        const QString words = gw::signInWords("\xE2\x9C\x93 Authentication complete.\n"
                                              "! Failed to copy one-time code to clipboard\n"
                                              "X failed to authenticate: the code expired\n");
        QCOMPARE(words, QStringLiteral("Authentication complete.\nfailed to authenticate: the code expired"));
    }

    // Spec 4.4's table, and the same pattern's other edges.
    void repositoryNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("ok");
        QTest::newRow("ordinary") << "someone/my-project.git2" << true;
        QTest::newRow("a dot first") << "someone/.github" << true;
        QTest::newRow("a dash first") << "someone/-oUpload" << false;
        QTest::newRow("dot dot") << "someone/.." << false;
        QTest::newRow("dot") << "someone/." << false;
        QTest::newRow("a space") << "someone/a b" << false;
        QTest::newRow("no owner") << "project" << false;
        QTest::newRow("two slashes") << "someone/a/b" << false;
        QTest::newRow("a line break") << "someone/a\nb" << false;
        // gh would read this as an option: the name goes first on its line.
        QTest::newRow("an owner with a dash first") << "-oUpload/project" << false;
        QTest::newRow("an owner of dots") << "../project" << false;
    }
    void repositoryNames()
    {
        QFETCH(QString, name);
        QFETCH(bool, ok);
        QCOMPARE(gw::isRepositoryName(name), ok);
    }

    // INV-2: a fork starts off; a private one, like any other, starts on.
    void forksStartOff()
    {
        const auto list = gw::parseRepositories(R"([
            {"nameWithOwner":"someone/mine","isPrivate":false,"isFork":false,"diskUsage":1},
            {"nameWithOwner":"someone/secret","isPrivate":true,"isFork":false,"diskUsage":2},
            {"nameWithOwner":"someone/theirs","isPrivate":false,"isFork":true,"diskUsage":3},
            {"nameWithOwner":"someone/-bad","isPrivate":false,"isFork":false,"diskUsage":4}])");
        QVERIFY(list);
        QCOMPARE(list->size(), 3);
        QVERIFY(list->at(0).startsOn());
        QVERIFY(list->at(1).startsOn());
        QVERIFY(list->at(1).isPrivate);
        QVERIFY(!list->at(2).startsOn());
        QCOMPARE(list->at(2).diskKiB, qint64(3));
        QCOMPARE(list->at(2).name(), QStringLiteral("theirs"));
    }

    void aDamagedListIsNotAnEmptyOne()
    {
        QVERIFY(!gw::parseRepositories("gh: unknown field"));
        QVERIFY(!gw::parseRepositories("{}"));
        QCOMPARE(gw::parseRepositories("[]")->size(), 0);
    }

    // Spec 4.6.
    void whichFolder_data()
    {
        QTest::addColumn<QString>("folder");
        QTest::addColumn<bool>("usable");
        const QString home = QDir::homePath();
        QTest::newRow("relative") << "Projects" << false;
        QTest::newRow("not clean") << QDir::tempPath() + "/a/../b" << false;
        QTest::newRow("the root") << "/" << false;
        QTest::newRow("a system folder") << "/usr/share/projects" << false;
        QTest::newRow("run") << "/run/user/projects" << false;
        QTest::newRow("a dot-folder at home") << home + "/.config/projects" << false;
        QTest::newRow("the home folder") << home << true;
        QTest::newRow("new, in the temporary folder") << QDir::tempPath() + "/grnd-no-such/deep/er" << true;
    }
    void whichFolder()
    {
        QFETCH(QString, folder);
        QFETCH(bool, usable);
        QCOMPARE(gw::githubFolderProblem(folder).isEmpty(), usable);
    }
    // GRND-0218 (V-197): a removable drive the desktop opened, under
    // /run/media, is not a system folder; the rest of /run is.
    void aRemovableDriveIsNotASystemFolder()
    {
        QVERIFY(!gw::isSystemFolder(QStringLiteral("/run/media/someone/Stick/projects")));
        QVERIFY(gw::isSystemFolder(QStringLiteral("/run/user/1000/projects")));
    }
    void aFileOrAnUnwritableParentIsRefused()
    {
        const QString file = m_dir->filePath(QStringLiteral("a-file"));
        writeFile(file, "x");
        QVERIFY(!gw::githubFolderProblem(file).isEmpty());
        QVERIFY(!gw::githubFolderProblem(file + QStringLiteral("/below")).isEmpty());
        if (::getuid() == 0)
            QSKIP("root writes into a folder it cannot write to");
        const QString locked = m_dir->filePath(QStringLiteral("locked"));
        QVERIFY(QDir().mkpath(locked));
        QVERIFY(QFile::setPermissions(locked, QFile::ReadOwner | QFile::ExeOwner));
        QVERIFY(!gw::githubFolderProblem(locked + QStringLiteral("/new")).isEmpty());
        QVERIFY(QFile::setPermissions(locked, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QCOMPARE(gw::nearestExistingFolder(locked + QStringLiteral("/new/deeper")), locked);
    }

    // GRND-0134: a link inside the home folder that leads to a hidden one is
    // refused, as is a link that cannot be followed.
    void aLinkToAHiddenFolderIsRefused()
    {
        const QString home = QFileInfo(m_dir->path()).canonicalFilePath() + QStringLiteral("/home");
        QVERIFY(QDir().mkpath(home + QStringLiteral("/.ssh")));
        QVERIFY(QFile::link(home + QStringLiteral("/.ssh"), home + QStringLiteral("/work")));
        QVERIFY(QFile::link(home + QStringLiteral("/no-such"), home + QStringLiteral("/dangling")));
        const QByteArray oldHome = qgetenv("HOME");
        qputenv("HOME", home.toUtf8());
        const QString viaLink = gw::githubFolderProblem(home + QStringLiteral("/work/proj"));
        const QString dangling = gw::githubFolderProblem(home + QStringLiteral("/dangling"));
        const QString plain = gw::githubFolderProblem(home + QStringLiteral("/Projects"));
        qputenv("HOME", oldHome);
        QVERIFY(!viaLink.isEmpty());
        QVERIFY(!dangling.isEmpty());
        QVERIFY2(plain.isEmpty(), qPrintable(plain));
    }

    void theChoicesRoundTrip()
    {
        const QString folder = m_dir->filePath(QStringLiteral("Projects"));
        QString why;
        const auto read = gw::readGithubChoices(gw::githubChoicesJson({folder, {"someone/a", "someone/b"}}), &why);
        QVERIFY2(read, qPrintable(why));
        QCOMPARE(read->folder, folder);
        QCOMPARE(read->repos, QStringList({"someone/a", "someone/b"}));
    }

    // INV-3: one bad name in each position, a shared last part, and a bad
    // folder each refuse the run before any step, and gh never runs.
    void aBadNameRefusesTheRun_data()
    {
        QTest::addColumn<QStringList>("repos");
        QTest::newRow("first") << QStringList{"someone/-oUpload", "someone/a", "someone/b"};
        QTest::newRow("middle") << QStringList{"someone/a", "someone/..", "someone/b"};
        QTest::newRow("last") << QStringList{"someone/a", "someone/b", "someone/a b"};
        QTest::newRow("an owner as an option") << QStringList{"-oUpload/a"};
        QTest::newRow("the same last part") << QStringList{"someone/a", "other/a"};
        QTest::newRow("none") << QStringList{};
    }
    void aBadNameRefusesTheRun()
    {
        QFETCH(QStringList, repos);
        QJsonArray list;
        for (const QString &repo : repos)
            list << repo;
        const QString folder = m_dir->filePath(QStringLiteral("Projects"));
        QByteArray out;
        QCOMPARE(worker({QStringLiteral("--copy-github"), choices(folder, list)}, &out), 2);
        QVERIFY2(out.contains("@@SETUP_REFUSED@@"), out.constData());
        QVERIFY(!out.contains("STEP_BEGIN"));
        QCOMPARE(calls(), QStringList());
        QVERIFY(!QFile::exists(folder)); // nothing was made either
    }
    void aBadFolderRefusesTheRun()
    {
        QCOMPARE(worker({QStringLiteral("--copy-github"), choices(QStringLiteral("/usr/projects"), {"someone/a"})}), 2);
        QCOMPARE(calls(), QStringList());
        QCOMPARE(worker({QStringLiteral("--copy-github"), m_dir->filePath(QStringLiteral("no-such-file"))}), 2);
        QCOMPARE(calls(), QStringList());
    }

    // INV-6, on the step's arguments; only a real git can show it obeys them.
    void aCopyNeverAsks()
    {
        const QList<gw::Step> steps = gw::githubCopySteps(QStringLiteral("/data/Projects"), QStringLiteral("someone/project"));
        QCOMPARE(steps.size(), 2);
        QCOMPARE(steps[0].argv, QStringList({"setsid", "-w", "env", "GIT_TERMINAL_PROMPT=0", "GIT_ASKPASS=", "SSH_ASKPASS=", "gh", "repo", "clone",
                                             "someone/project", "/data/Projects/.project.partial"}));
        QCOMPARE(steps[1].argv, QStringList({"mv", "-n", "-T", "--", "/data/Projects/.project.partial", "/data/Projects/project"}));
    }

    // INV-7.
    void onlyTheInstallIsRoot()
    {
        const gw::Step install = gw::githubToolsStep();
        QVERIFY(install.needsRoot);
        QCOMPARE(install.tool, gw::Step::Tool::Zypper);
        QCOMPARE(install.argv, QStringList({"zypper", "-n", "install", "git", "gh"}));
        QList<gw::Step> copies = gw::githubCopySteps(QStringLiteral("/data/P"), QStringLiteral("someone/a"));
        copies << gw::makeGithubFolderStep(QStringLiteral("/data/P")) << gw::setupGitStep();
        for (const gw::Step &step : std::as_const(copies))
            QVERIFY2(!step.needsRoot, qPrintable(step.argv.join(QLatin1Char(' '))));
    }

    void theSurveyStopsAtTheFirstGap()
    {
        const gw::CheckContext context{gw::FileReader()};
        qputenv("FAKE_NO_GH", "1");
        gw::GithubSurvey survey = gw::surveyGithub(context);
        QCOMPARE(survey.missing, QStringList{"gh"});
        QVERIFY(!calls().join(QLatin1Char('\n')).contains(QLatin1String("gh auth")));
        qunsetenv("FAKE_NO_GH");

        survey = gw::surveyGithub(context);
        QVERIFY(survey.missing.isEmpty());
        QVERIFY(!survey.signedIn);
        QVERIFY(survey.repositories.isEmpty());

        writeFile(m_env.value(QStringLiteral("FAKE_SIGNED_IN")), "");
        survey = gw::surveyGithub(context);
        QVERIFY(survey.signedIn);
        // GRND-0161: only the account in use on github.com counts; without
        // these, a dead sign-in on any other account reads as signed out.
        QVERIFY(calls().contains(QStringLiteral("gh auth status --hostname github.com --active")));
        QCOMPARE(survey.account, QStringLiteral("someone"));
        QCOMPARE(survey.repositories.size(), 1);
        QVERIFY(!survey.listDamaged);
        QVERIFY(calls().contains(QStringLiteral("gh repo list --limit 1000 --json nameWithOwner,isPrivate,isFork,diskUsage")));
    }

    // GRND-0204: once signed in, the account and the list are asked for
    // together, since neither needs the other.
    void theAccountAndTheListAreAskedForTogether()
    {
        writeFile(m_env.value(QStringLiteral("FAKE_SIGNED_IN")), "");
        qputenv("FAKE_MEET", m_dir->filePath(QStringLiteral("meet")).toUtf8());
        const auto unset = qScopeGuard([] { qunsetenv("FAKE_MEET"); });
        const gw::GithubSurvey survey = gw::surveyGithub(gw::CheckContext{gw::FileReader()});
        QCOMPARE(survey.account, QStringLiteral("someone"));
        QCOMPARE(survey.repositories.size(), 1);
        QVERIFY2(calls().contains(QStringLiteral("met user")), qPrintable(calls().join(QLatin1Char('\n'))));
        QVERIFY(calls().contains(QStringLiteral("met list")));
    }

    // The job's page: the code shown large, copied and opened from buttons,
    // and on gh's exit 0 the page is done.
    void theSignInPageShowsTheCode()
    {
        gw::GithubChoice choice;
        choice.survey = [] { return gw::surveyGithub(gw::CheckContext(gw::FileReader())); };
        QWizard wizard;
        auto *page = new gw::GithubSignInPage(&choice);
        wizard.addPage(page);
        wizard.addPage(new QWizardPage);
        wizard.show();
        QVERIFY(!page->isComplete());
        auto *start = page->findChild<QPushButton *>(QStringLiteral("signIn"));
        auto *code = page->findChild<QLabel *>(QStringLiteral("oneTimeCode"));
        QVERIFY(start && code);
        QVERIFY(!code->isVisible());
        start->click();
        QTRY_COMPARE(code->text(), QStringLiteral("ABCD-1234"));
        QVERIFY(code->isVisible());
        QVERIFY(!start->isEnabled());
        QVERIFY(calls().contains(QStringLiteral("gh auth login --hostname github.com --git-protocol https --web")));
        writeFile(qEnvironmentVariable("FAKE_GH_CONTINUE"), "");
        QTRY_VERIFY_WITH_TIMEOUT(wizard.currentPage() != page, 10000);
        QVERIFY(choice.found.signedIn);
        // GRND-0115: only the plain-file warning is kept, in Groundwork's words.
        QVERIFY2(choice.signInNote.contains(QLatin1String("plain file")), qPrintable(choice.signInNote));
        QVERIFY2(!choice.signInNote.contains(QLatin1Char('!')), qPrintable(choice.signInNote));
    }

    // Spec 6: the code expired or was declined; the button starts afresh.
    void aFailedSignInSaysWhyAndCanBeTriedAgain()
    {
        qputenv("FAKE_LOGIN_FAILS", "1");
        writeFile(qEnvironmentVariable("FAKE_GH_CONTINUE"), "");
        gw::GithubChoice choice;
        QWizard wizard;
        auto *page = new gw::GithubSignInPage(&choice);
        wizard.addPage(page);
        wizard.show();
        auto *start = page->findChild<QPushButton *>(QStringLiteral("signIn"));
        auto *status = page->findChild<QLabel *>(QStringLiteral("signInStatus"));
        QVERIFY(start && status);
        start->click();
        QTRY_VERIFY_WITH_TIMEOUT(start->isEnabled(), 10000);
        QVERIFY2(status->text().contains(QLatin1String("the code expired")), qPrintable(status->text()));
        QVERIFY(!page->isComplete());
    }

    // Leaving the page ends the waiting gh (spec 4.3), which stored nothing.
    void leavingThePageEndsTheSignIn()
    {
        gw::GithubChoice choice;
        QWizard wizard;
        auto *first = new QWizardPage;
        wizard.addPage(first);
        auto *page = new gw::GithubSignInPage(&choice);
        wizard.addPage(page);
        wizard.show();
        wizard.next();
        page->findChild<QPushButton *>(QStringLiteral("signIn"))->click();
        auto *code = page->findChild<QLabel *>(QStringLiteral("oneTimeCode"));
        QTRY_COMPARE(code->text(), QStringLiteral("ABCD-1234"));
        wizard.back();
        QTRY_VERIFY(!page->isSigningIn());
        QVERIFY(!QFile::exists(qEnvironmentVariable("FAKE_SIGNED_IN")));
    }

    // INV-1: every command the job can run, none asking for the token.
    void theTokenIsNeverRead()
    {
        // Sign in, read the list, copy.
        writeFile(qEnvironmentVariable("FAKE_GH_CONTINUE"), "");
        gw::GithubChoice choice;
        choice.survey = [] { return gw::surveyGithub(gw::CheckContext(gw::FileReader())); };
        QWizard wizard;
        auto *page = new gw::GithubSignInPage(&choice);
        wizard.addPage(page);
        wizard.addPage(new QWizardPage);
        wizard.show();
        page->findChild<QPushButton *>(QStringLiteral("signIn"))->click();
        QTRY_VERIFY_WITH_TIMEOUT(wizard.currentPage() != page, 10000);
        const QString folder = m_dir->filePath(QStringLiteral("Projects"));
        QCOMPARE(worker({QStringLiteral("--copy-github"), choices(folder, {"someone/project"})}), 0);
        const QStringList ran = calls();
        QVERIFY(ran.contains(QStringLiteral("gh repo clone someone/project ") + folder + QStringLiteral("/.project.partial")));
        for (const QString &call : ran) {
            QVERIFY2(!call.contains(QLatin1String("token")), qPrintable(call));
            QVERIFY2(!call.contains(QLatin1String("hosts.yml")), qPrintable(call));
        }
    }

    // INV-1: the code reaches the page and nothing else: no message this
    // program logs and no file it writes, through to a finished sign-in.
    void theCodeIsNotLogged()
    {
        g_messages.clear();
        const QtMessageHandler old = qInstallMessageHandler(keepMessage);
        const auto restore = qScopeGuard([old] { qInstallMessageHandler(old); });
        gw::GithubChoice choice;
        choice.survey = [] { return gw::surveyGithub(gw::CheckContext(gw::FileReader())); };
        QWizard wizard;
        auto *page = new gw::GithubSignInPage(&choice);
        wizard.addPage(page);
        wizard.addPage(new QWizardPage);
        wizard.show();
        page->findChild<QPushButton *>(QStringLiteral("signIn"))->click();
        QTRY_COMPARE(page->findChild<QLabel *>(QStringLiteral("oneTimeCode"))->text(), QStringLiteral("ABCD-1234"));
        writeFile(qEnvironmentVariable("FAKE_GH_CONTINUE"), "");
        QTRY_VERIFY_WITH_TIMEOUT(wizard.currentPage() != page, 10000);
        QVERIFY(choice.found.signedIn);
        for (const QString &message : std::as_const(g_messages))
            QVERIFY2(!message.contains(QLatin1String("ABCD-1234")), qPrintable(message));
        QVERIFY(!everythingWritten().contains("ABCD-1234"));
    }

    // GRND-0176: a list gh could not give is damaged, never an empty one.
    void aListGhCouldNotGiveIsDamaged()
    {
        writeFile(qEnvironmentVariable("FAKE_SIGNED_IN"), "");
        qputenv("FAKE_LIST_FAILS", "1");
        const gw::GithubSurvey survey = gw::surveyGithub(gw::CheckContext(gw::FileReader()));
        QVERIFY(survey.signedIn);
        QVERIFY(survey.listDamaged);
        QVERIFY(survey.repositories.isEmpty());
    }

    // GRND-0176: choices that cannot be written stop the copy, saying where.
    void choicesThatCannotBeWrittenStopTheCopy()
    {
        const QString notAFolder = m_dir->filePath(QStringLiteral("a-file"));
        writeFile(notAFolder, "x");
        gw::GithubChoice choice;
        choice.choicesPath = notAFolder + QStringLiteral("/github-choices.json");
        gw::GithubFolderPage page(&choice);
        QVERIFY(!page.validatePage());
        bool said = false;
        for (const QLabel *label : page.findChildren<QLabel *>())
            said = said || (!label->isHidden() && label->text().contains(QLatin1String("could not be written")));
        QVERIFY(said);
    }

    // GRND-0176: the plain-file warning from signing in shows on the
    // projects page.
    void theSignInWarningShowsWithTheProjects()
    {
        gw::GithubChoice choice;
        choice.signInNote = QStringLiteral("kept in a plain file");
        choice.found.signedIn = true;
        choice.found.repositories = *gw::parseRepositories(
            R"([{"nameWithOwner":"someone/project","isPrivate":false,"isFork":false,"diskUsage":10}])");
        gw::GithubProjectsPage page(&choice);
        page.initializePage();
        bool shown = false;
        for (const QLabel *label : page.findChildren<QLabel *>())
            shown = shown || (!label->isHidden() && label->text().contains(choice.signInNote));
        QVERIFY(shown);
    }

    // GRND-0176: Copy puts the code on the clipboard; Open opens GitHub's
    // device page.
    void copyAndOpenDoWhatTheySay()
    {
        QDesktopServices::setUrlHandler(QStringLiteral("https"), this, "openUrl");
        const auto unset = qScopeGuard([] { QDesktopServices::unsetUrlHandler(QStringLiteral("https")); });
        m_opened.clear();
        gw::GithubChoice choice;
        QWizard wizard;
        auto *page = new gw::GithubSignInPage(&choice);
        wizard.addPage(page);
        wizard.show();
        page->findChild<QPushButton *>(QStringLiteral("signIn"))->click();
        QTRY_COMPARE(page->findChild<QLabel *>(QStringLiteral("oneTimeCode"))->text(), QStringLiteral("ABCD-1234"));
        QApplication::clipboard()->clear();
        page->findChild<QPushButton *>(QStringLiteral("copyCode"))->click();
        QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("ABCD-1234"));
        page->findChild<QPushButton *>(QStringLiteral("openBrowser"))->click();
        QCOMPARE(m_opened, QUrl(QStringLiteral("https://github.com/login/device")));
    }

    // GRND-0176: gh that cannot start ends the sign-in, and it can be tried again.
    void ghThatCannotStartCanBeTriedAgain()
    {
        QVERIFY(QFile::remove(m_bin + QStringLiteral("/gh")));
        qputenv("PATH", m_bin.toUtf8()); // cleanup() puts it back
        gw::GithubChoice choice;
        QWizard wizard;
        auto *page = new gw::GithubSignInPage(&choice);
        wizard.addPage(page);
        wizard.show();
        auto *start = page->findChild<QPushButton *>(QStringLiteral("signIn"));
        auto *status = page->findChild<QLabel *>(QStringLiteral("signInStatus"));
        start->click();
        QTRY_VERIFY(start->isEnabled());
        QVERIFY2(status->text().contains(QLatin1String("did not finish")), qPrintable(status->text()));
        QVERIFY(!page->isComplete());
    }
    // GRND-0217 (V-061): a project size GitHub could not mean is held to a
    // bound, so adding sizes up cannot overflow.
    void aNonsenseSizeIsBounded()
    {
        const auto list = gw::parseRepositories(R"([
            {"nameWithOwner":"someone/huge","isPrivate":false,"isFork":false,"diskUsage":1e18},
            {"nameWithOwner":"someone/beyond","isPrivate":false,"isFork":false,"diskUsage":1e300},
            {"nameWithOwner":"someone/less","isPrivate":false,"isFork":false,"diskUsage":-5}])");
        QVERIFY(list);
        QCOMPARE(list->size(), 3);
        for (const gw::Repository &repository : *list) {
            QVERIFY2(repository.diskKiB >= 0 && repository.diskKiB <= gw::kMaxRepositoryKiB,
                     qPrintable(repository.nameWithOwner));
        }
        QCOMPARE(list->at(0).diskKiB, gw::kMaxRepositoryKiB);
        QCOMPARE(list->at(2).diskKiB, qint64(0));
    }
};

QTEST_MAIN(TstGithub)
#include "tst_github.moc"
