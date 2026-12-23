#include "askpassdialog.h"

#include "passwordchannel.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

#include <cstdio>

namespace gw {

AskpassDialog::AskpassDialog(const QString &sudoPrompt, QWidget *parent)
    : QDialog(parent), m_field(new QLineEdit(this))
{
    setWindowTitle(tr("Groundwork"));
    auto *why = new QLabel(tr("Groundwork needs administrator rights to make the changes you chose."), this);
    why->setWordWrap(true);
    // The Worker has sudo pass only whose password it wants (%p), so the
    // box can say it plainly (GRND-0046). Anything else, such as PAM's own
    // prompt, is shown as it is.
    const QString account = sudoPrompt.trimmed();
    static const QRegularExpression kBareName(QStringLiteral("^[^\\s:]+$"));
    QString text = account;
    if (account == QLatin1String("root"))
        text = tr("Type the administrator password (the password for root).");
    else if (kBareName.match(account).hasMatch())
        text = tr("Type your password (the password for %1).").arg(account);
    auto *prompt = new QLabel(text, this);
    prompt->setTextFormat(Qt::PlainText); // it comes from sudo or PAM (GRND-0141)
    prompt->setWordWrap(true);
    prompt->setBuddy(m_field);
    m_field->setEchoMode(QLineEdit::Password);
    m_field->setAccessibleName(tr("Password"));
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    // Labelled here: Qt has no words of its own for some languages offered.
    buttons->button(QDialogButtonBox::Ok)->setText(tr("OK"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("Cancel"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(why);
    layout->addWidget(prompt);
    layout->addWidget(m_field);
    layout->addWidget(buttons);
    m_field->setFocus();
}

QString AskpassDialog::password() const { return m_field->text(); }

int runAskpass(const QString &sudoPrompt)
{
    // Started from the window, the window shows the box (GRND-0102).
    if (const QString channel = qEnvironmentVariable(kAskpassSocketVar); !channel.isEmpty()) {
        QByteArray reply;
        switch (askWindow(channel, sudoPrompt, &reply)) {
        case Asked::Answered:
            std::fwrite(reply.constData(), 1, size_t(reply.size()), stdout);
            std::fflush(stdout);
            wipe(reply);
            return 0;
        case Asked::Cancelled:
            return 1;
        case Asked::NoChannel:
            break;
        }
    }
    AskpassDialog dialog(sudoPrompt);
    if (dialog.exec() != QDialog::Accepted)
        return 1;
    QString typed = dialog.password();
    QByteArray bytes = typed.toUtf8() + '\n';
    std::fwrite(bytes.constData(), 1, size_t(bytes.size()), stdout);
    std::fflush(stdout);
    wipe(typed);
    wipe(bytes);
    return 0;
}

} // namespace gw
