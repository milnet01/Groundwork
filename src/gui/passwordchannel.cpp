#include "passwordchannel.h"

#include <QDeadlineTimer>
#include <QDir>
#include <QFile>
#include <QSocketNotifier>

#include <cerrno>
#include <cstring>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>

namespace gw {

namespace {

// The prompt is a user name or one line of PAM's; more is not a prompt.
constexpr qsizetype kMaxPrompt = 4096;

bool fillAddress(const QString &path, sockaddr_un *address)
{
    const QByteArray bytes = QFile::encodeName(path);
    if (bytes.size() >= qsizetype(sizeof address->sun_path))
        return false;
    std::memset(address, 0, sizeof *address);
    address->sun_family = AF_UNIX;
    std::memcpy(address->sun_path, bytes.constData(), size_t(bytes.size()));
    return true;
}

// Reads until the other end shuts its side, or limit bytes, or the
// deadline passes: each read waits only for what is left of it.
QByteArray readAll(int fd, qsizetype limit, QDeadlineTimer deadline = QDeadlineTimer(QDeadlineTimer::Forever))
{
    QByteArray data;
    constexpr qsizetype kChunk = 512;
    data.reserve(limit + kChunk); // no regrowth leaves a stray copy of a password
    char buffer[kChunk];
    while (data.size() < limit) {
        if (!deadline.isForever()) {
            const qint64 left = deadline.remainingTime();
            if (left <= 0)
                break;
            timeval wait{time_t(left / 1000), suseconds_t((left % 1000) * 1000)};
            ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);
        }
        const ssize_t got = ::read(fd, buffer, sizeof buffer);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0)
            break;
        data.append(buffer, got);
    }
    ::explicit_bzero(buffer, sizeof buffer);
    return data;
}

void writeAll(int fd, const QByteArray &data)
{
    qsizetype done = 0;
    while (done < data.size()) {
        const ssize_t put = ::send(fd, data.constData() + done, size_t(data.size() - done), MSG_NOSIGNAL);
        if (put < 0 && errno == EINTR)
            continue;
        if (put <= 0)
            return;
        done += put;
    }
}

} // namespace

PasswordChannel::PasswordChannel(QObject *parent) : QObject(parent) {}

PasswordChannel::~PasswordChannel() { close(); }

bool PasswordChannel::listen()
{
    if (m_fd >= 0)
        return true;
    // mkdtemp makes the folder the user's alone (mode 0700), so no other
    // account can reach the socket inside it.
    QString base = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (base.isEmpty())
        base = QDir::tempPath();
    QByteArray dir = QFile::encodeName(base + QStringLiteral("/groundwork-XXXXXX"));
    if (!::mkdtemp(dir.data()))
        return false;
    m_dir = QFile::decodeName(dir);
    m_path = m_dir + QStringLiteral("/askpass");
    sockaddr_un address;
    m_fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (m_fd < 0 || !fillAddress(m_path, &address)
        || ::bind(m_fd, reinterpret_cast<sockaddr *>(&address), sizeof address) != 0 || ::listen(m_fd, 4) != 0) {
        close();
        return false;
    }
    m_notifier = new QSocketNotifier(m_fd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &PasswordChannel::take);
    return true;
}

void PasswordChannel::close()
{
    refuse();
    delete m_notifier;
    m_notifier = nullptr;
    if (m_fd >= 0)
        ::close(m_fd);
    m_fd = -1;
    if (!m_path.isEmpty())
        QFile::remove(m_path);
    if (!m_dir.isEmpty())
        QDir().rmdir(m_dir);
    m_path.clear();
    m_dir.clear();
}

void PasswordChannel::take()
{
    const int client = ::accept4(m_fd, nullptr, nullptr, SOCK_CLOEXEC);
    if (client < 0)
        return;
    // Askpass mode sends its prompt as soon as it connects; one that sends
    // nothing, or a byte at a time, must not hold the window past 2 s.
    const QString prompt = QString::fromLocal8Bit(readAll(client, kMaxPrompt, QDeadlineTimer(2000)));
    refuse();
    m_client = client;
    emit asked(prompt);
}

void PasswordChannel::reply(const QString &password)
{
    if (m_client >= 0) {
        QByteArray bytes = password.toUtf8() + '\n';
        writeAll(m_client, bytes);
        wipe(bytes);
    }
    refuse();
}

// Hanging up with nothing written reads as Cancel.
void PasswordChannel::refuse()
{
    if (m_client >= 0)
        ::close(m_client);
    m_client = -1;
}

Asked askWindow(const QString &path, const QString &sudoPrompt, QByteArray *password)
{
    sockaddr_un address;
    if (!fillAddress(path, &address))
        return Asked::NoChannel;
    const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return Asked::NoChannel;
    if (::connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof address) != 0) {
        ::close(fd);
        return Asked::NoChannel;
    }
    writeAll(fd, sudoPrompt.toLocal8Bit());
    ::shutdown(fd, SHUT_WR);
    // No limit on the wait: the user may take their time to type.
    *password = readAll(fd, kMaxPrompt);
    ::close(fd);
    return password->isEmpty() ? Asked::Cancelled : Asked::Answered;
}

void wipe(QByteArray &bytes)
{
    if (!bytes.isEmpty())
        ::explicit_bzero(bytes.data(), size_t(bytes.size()));
}

void wipe(QString &text)
{
    if (!text.isEmpty())
        ::explicit_bzero(text.data(), size_t(text.size()) * sizeof(QChar));
}

} // namespace gw
