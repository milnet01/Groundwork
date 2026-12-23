#include "systemdconfig.h"

namespace gw {

QStringList SystemdFiles::inReadingOrder() const { return main.isEmpty() ? dropIns : QStringList{main} + dropIns; }

SystemdFiles systemdFiles(const CheckContext &context, const QStringList &dirs, const QString &name)
{
    SystemdFiles files;
    for (auto dir = dirs.crbegin(); dir != dirs.crend(); ++dir)
        if (context.fileExists(*dir + name)) {
            files.main = *dir + name;
            break;
        }
    QMap<QString, QString> dropIns;
    const QString dropInDir = name + QStringLiteral(".d/");
    for (const QString &dir : dirs)
        for (const QStringList names = context.entries(dir + dropInDir); const QString &file : names)
            if (file.endsWith(QLatin1String(".conf")))
                dropIns.insert(file, dir + dropInDir + file);
    files.dropIns = dropIns.values();
    return files;
}

QMap<QByteArray, QByteArray> systemdSettings(const CheckContext &context, const QStringList &files,
                                             const QList<QByteArray> &keys)
{
    QMap<QByteArray, QByteArray> settings;
    for (const QString &file : files)
        for (const QList<QByteArray> lines = context.readFile(file).value_or(QByteArray()).split('\n');
             const QByteArray &line : lines) {
            const qsizetype eq = line.indexOf('=');
            const QByteArray key = line.left(eq).trimmed();
            if (eq > 0 && keys.contains(key))
                settings.insert(key, line.mid(eq + 1).trimmed());
        }
    return settings;
}

} // namespace gw
