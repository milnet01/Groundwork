#include "realpath.h"

#include <QDir>
#include <QFileInfo>

namespace gw {

QString realPath(const QString &path)
{
    QFileInfo info(path);
    QString rest;
    // A link that exists but leads nowhere stops the walk, so it is resolved
    // (and fails) rather than skipped.
    while (!info.exists() && !info.isSymLink() && !info.isRoot()) {
        rest.prepend(QLatin1Char('/') + info.fileName());
        info.setFile(info.path());
    }
    const QString real = info.canonicalFilePath();
    return real.isEmpty() ? QString() : QDir::cleanPath(real + rest);
}

QStringList homeFolders()
{
    const QString home = QDir::homePath();
    const QString real = QFileInfo(home).canonicalFilePath();
    return real.isEmpty() || real == home ? QStringList{home} : QStringList{home, real};
}

bool isAtOrBelow(const QString &path, const QString &dir)
{
    return path == dir || path.startsWith(dir + QLatin1Char('/'));
}

bool isSystemFolder(const QString &path)
{
    if (path == QLatin1String("/"))
        return true;
    for (const char *dir : {"/bin", "/boot", "/dev", "/etc", "/lib", "/lib64", "/opt", "/proc", "/root", "/sbin", "/sys",
                            "/usr", "/var"}) {
        if (isAtOrBelow(path, QLatin1String(dir)))
            return true;
    }
    return isAtOrBelow(path, QStringLiteral("/run")) && !isAtOrBelow(path, QStringLiteral("/run/media"));
}

bool isInHiddenHomeFolder(const QString &path)
{
    for (const QString &home : homeFolders()) {
        if (!isAtOrBelow(path, home))
            continue;
        for (const QString &part : path.mid(home.size()).split(QLatin1Char('/'), Qt::SkipEmptyParts)) {
            if (part.startsWith(QLatin1Char('.')))
                return true;
        }
    }
    return false;
}

} // namespace gw
