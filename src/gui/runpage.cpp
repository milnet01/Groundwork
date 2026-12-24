#include "runpage.h"

#include "askpassdialog.h"
#include "core/markers.h"
#include "passwordchannel.h"
#include "scrolledpage.h"

#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QProcess>
#include <QPushButton>
#include <QStandardPaths>
#include <QToolButton>
#include <QVBoxLayout>

namespace gw {

RunPage::RunPage(QWidget *parent)
    : QWizardPage(parent), m_passwords(new PasswordChannel(this)), m_rows(new QVBoxLayout), m_hintLabel(new QLabel(this)),
      m_summary(new QLabel(this)), m_progress(new QProgressBar(this)), m_now(new QLabel(this)),
      m_details(new QPlainTextEdit(this)),
      m_oneUp(new QPushButton(tr("Open OneUp to keep this computer up to date"), this))
{
    setTitle(tr("Setting up"));
    setSubTitle(tr("You can close this window; Groundwork then stops after the current step."));
    // The Worker's text, which may quote a saved file, is never markup.
    for (QLabel *label : {m_hintLabel, m_summary, m_now}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
    }
    // The theme's own text colour, so it has the most contrast in any theme.
    m_now->setObjectName(QStringLiteral("nowDoing"));
    QFont large = m_now->font();
    large.setBold(true);
    large.setPointSizeF(large.pointSizeF() * 1.5);
    m_now->setFont(large);
    m_progress->setRange(0, 0);
    m_progress->setValue(0);
    m_details->setReadOnly(true);
    m_details->hide();
    // OneUp keeps a machine up to date after setup (design, The levels).
    // Its program is `oneup` (OneUp's data/za.co.antsprojectshub.OneUp.desktop).
    m_oneUp->hide();
    connect(m_oneUp, &QPushButton::clicked, this, [] {
        QProcess::startDetached(QStandardPaths::findExecutable(QStringLiteral("oneup")), {});
    });
    auto *toggle = new QToolButton(this);
    toggle->setText(tr("Show details"));
    toggle->setCheckable(true);
    connect(toggle, &QToolButton::toggled, m_details, &QWidget::setVisible);

    // A long run scrolls rather than growing past the screen.
    QVBoxLayout *layout = m_content = scrolled(this);
    layout->addWidget(m_progress);
    layout->addWidget(m_now);
    layout->addLayout(m_rows);
    layout->addWidget(m_hintLabel);
    layout->addWidget(m_summary);
    layout->addWidget(m_oneUp);
    layout->addWidget(toggle);
    layout->addWidget(m_details);

    connect(m_passwords, &PasswordChannel::asked, this, &RunPage::askPassword);

    m_process.setProcessChannelMode(QProcess::SeparateChannels);
    connect(&m_process, &QProcess::readyReadStandardOutput, this, &RunPage::readOutput);
    connect(&m_process, &QProcess::readyReadStandardError, this,
            [this] { m_details->appendPlainText(QString::fromUtf8(m_process.readAllStandardError())); });
    connect(&m_process, &QProcess::finished, this, &RunPage::finish);
    // A Worker that never started sends no finished signal.
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        m_details->appendPlainText(m_process.errorString());
        finish();
    });
}

void RunPage::finish()
{
    readOutput();
    if (!m_pending.isEmpty())
        handleLine(m_pending);
    m_pending.clear();
    m_passwords->close();
    delete m_passwordForm;
    m_now->clear();
    if (m_summary->text().isEmpty())
        m_summary->setText(tr("Groundwork stopped unexpectedly. The details below say why."));
    m_oneUp->setVisible(m_offersOneUp && !QStandardPaths::findExecutable(QStringLiteral("oneup")).isEmpty());
    emit completeChanged();
    emit runFinished();
}

// The password box's form, shown in the page under the progress bar and
// above the rows rather than over them, so nothing pops up (GRND-0108).
void RunPage::askPassword(const QString &sudoPrompt)
{
    if (m_refusingPasswords) {
        m_passwords->refuse();
        return;
    }
    delete m_passwordForm;
    auto *form = new AskpassDialog(sudoPrompt, this);
    form->setWindowFlags(Qt::Widget);
    m_content->insertWidget(1, form);
    connect(form, &QDialog::finished, this, [this, form](int result) {
        if (result == QDialog::Accepted) {
            QString typed = form->password();
            m_passwords->reply(typed);
            wipe(typed); // GRND-0142
        } else
            m_passwords->refuse();
        form->deleteLater();
    });
    m_passwordForm = form;
    form->show();
    form->passwordField()->setFocus();
}

void RunPage::refusePasswords()
{
    m_refusingPasswords = true;
    delete m_passwordForm;
    m_passwords->refuse();
}

RunPage::~RunPage()
{
    // m_process outlives the other members, and its destructor waits for
    // the Worker and may read its last output; this page must not hear it.
    m_process.disconnect(this);
}

void RunPage::start(const QString &program, const QStringList &arguments,
                    const QList<QPair<QString, QString>> &titles)
{
    for (const auto &[id, title] : titles) {
        auto *label = new QLabel(tr("%1: waiting").arg(title), this);
        label->setTextFormat(Qt::PlainText); // a carried title is the saved file's text
        label->setWordWrap(true);
        label->setProperty("title", title);
        m_rows->addWidget(label);
        m_status.insert(id, label);
    }
    // One step moves the bar only when it ends, so until then it shows busy.
    m_progress->setRange(0, titles.size() > 1 ? int(titles.size()) : 0);
    m_progress->setValue(0);
    // A later run on this page, such as removing secrets, says its own outcome.
    m_summary->clear();
    m_started = true;
    m_refusingPasswords = false;
    m_passwordRefused = false;
    // The Worker's sudo passes this on to askpass mode, which then asks
    // this page for the password (GRND-0102, GRND-0108).
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    if (m_passwords->listen())
        env.insert(QString::fromLatin1(kAskpassSocketVar), m_passwords->path());
    m_process.setProcessEnvironment(env);
    m_process.start(program, arguments);
    emit completeChanged();
}

bool RunPage::isComplete() const { return m_started && !isRunning(); }

bool RunPage::endedOk() const
{
    return m_started && !isRunning() && m_process.error() != QProcess::FailedToStart
           && m_process.exitStatus() == QProcess::NormalExit && m_process.exitCode() == 0;
}

void RunPage::cleanupPage()
{
    qDeleteAll(m_status);
    m_status.clear();
    m_hints.clear();
    m_hintLabel->clear();
    m_summary->clear();
    m_now->clear();
    m_progress->setRange(0, 0);
    m_progress->setValue(0);
    m_details->clear();
    m_oneUp->hide();
    m_started = false;
}

QString RunPage::statusOf(const QString &id) const
{
    const QLabel *label = m_status.value(id);
    return label ? label->text() : QString();
}

QString RunPage::summary() const { return m_summary->text(); }

QString RunPage::passwordRefusedSummary(int failed) const
{
    QString text = tr("Finished, but the password was not accepted, so the items that need it were skipped. Run "
                      "Groundwork again to do them.");
    if (failed > 0)
        text += QLatin1Char(' ') + tr("%n other item(s) could not be completed.", nullptr, failed);
    return text;
}

void RunPage::readOutput()
{
    m_pending += QString::fromUtf8(m_process.readAllStandardOutput());
    qsizetype nl;
    while ((nl = m_pending.indexOf(QLatin1Char('\n'))) >= 0) {
        handleLine(m_pending.left(nl));
        m_pending.remove(0, nl + 1);
    }
}

void RunPage::handleLine(const QString &line)
{
    const auto marker = parseMarker(line);
    if (!marker) {
        m_details->appendPlainText(line);
        return;
    }
    const QStringList &f = marker->fields;
    auto setStatus = [this](const QString &id, const QString &text) {
        if (QLabel *label = m_status.value(id)) {
            label->setText(tr("%1: %2").arg(label->property("title").toString(), text));
            return label;
        }
        return static_cast<QLabel *>(nullptr);
    };
    if (marker->name == QLatin1String("STEP_BEGIN")) {
        if (const QLabel *label = setStatus(f.value(0), tr("working…")))
            m_now->setText(label->text());
    } else if (marker->name == QLatin1String("ACTION")) {
        if (const QLabel *label = setStatus(f.value(0), f.value(1)))
            m_now->setText(label->text());
    } else if (marker->name == QLatin1String("STEP_END")) {
        const QString result = f.value(1);
        QString text = result == QLatin1String("ok")     ? tr("done")
                       : result == QLatin1String("skip") ? tr("skipped")
                                                          : tr("failed");
        if (!f.value(2).isEmpty())
            text += QStringLiteral(" — ") + f.value(2);
        if (setStatus(f.value(0), text)) {
            if (m_progress->maximum() == 0) // a one-step run, shown busy
                m_progress->setRange(0, 1);
            m_progress->setValue(m_progress->value() + 1);
        }
    } else if (marker->name == QLatin1String("HINT")) {
        m_hints << f.value(1);
        m_hintLabel->setText(m_hints.join(QLatin1Char('\n')));
    } else if (marker->name == QLatin1String("AUTH") && f.value(0) == QLatin1String("failed")) {
        // A one-item job sends this after DONE, having changed nothing; a
        // run of items sends it before DONE and goes on (GRND-0157).
        m_passwordRefused = true;
        m_summary->setText(tr("The password was not accepted, so nothing was changed."));
    } else if (marker->name == QLatin1String("UNSUPPORTED") || marker->name == QLatin1String("SETUP_REFUSED")) {
        m_summary->setText(f.value(0));
    } else if (marker->name == QLatin1String("DONE")) {
        const int failed = f.value(1).toInt();
        if (f.value(2) == QLatin1String("1"))
            m_summary->setText(tr("Stopped. Nothing after the last finished step was changed."));
        else if (m_passwordRefused)
            m_summary->setText(passwordRefusedSummary(failed));
        else if (failed > 0)
            m_summary->setText(tr("Finished, but %n item(s) could not be completed.", nullptr, failed));
        else
            m_summary->setText(tr("All done."));
    }
}

} // namespace gw
