// Reads system files for checks. Every path is resolved under a root
// directory, which is "/" in use and a temporary tree in tests, so no test
// reads the real system (docs/design.md, What every part does the same way).
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <optional>

namespace gw {

class FileReader
{
public:
    explicit FileReader(QString root = QStringLiteral("/"));

    // The file's bytes, or nothing if it is absent or unreadable.
    std::optional<QByteArray> read(const QString &absolutePath) const;
    bool exists(const QString &absolutePath) const;
    // Names of the entries directly inside a directory, sorted; empty if
    // the directory is absent. Hidden entries only when asked.
    QStringList entries(const QString &absoluteDir, bool hidden = false) const;
    // False only for a directory that is there and may not be listed, whose
    // empty entries() therefore says nothing about what it holds.
    bool canList(const QString &absoluteDir) const;
    // The file name a symbolic link points at, such as a sysfs device's
    // driver; empty if the path is not a link.
    QString linkTargetName(const QString &absolutePath) const;

private:
    QString resolve(const QString &absolutePath) const;
    QString m_root;
};

} // namespace gw
