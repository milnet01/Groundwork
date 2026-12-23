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

} // namespace gw
