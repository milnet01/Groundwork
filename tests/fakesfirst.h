// The fakes a test puts first on PATH stand in for real commands such as sudo
// and zypper. One that was not written, or cannot run, lets the real command
// run in its place (GRND-0137), so a test starts nothing until this passes.
#pragma once

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QtTest>

namespace gw_test {

// True when no check has failed yet (a fake's write may have) and each fake
// in bin, and each required name, resolves on path to bin's own copy.
// Otherwise records a failure naming the first that does not.
inline bool fakesFirst(const QString &bin, const QString &path, QStringList required)
{
    if (QTest::currentTestFailed())
        return false;
    const QStringList dirs = path.split(QLatin1Char(':'));
    for (const QFileInfo &fake : QDir(bin).entryInfoList(QDir::Files))
        required << fake.fileName();
    for (const QString &name : std::as_const(required)) {
        if (QStandardPaths::findExecutable(name, dirs) != QDir(bin).filePath(name)) {
            QTest::qFail(qPrintable(QStringLiteral("the fake %1 cannot run, so the real one would").arg(name)),
                         __FILE__, __LINE__);
            return false;
        }
    }
    return true;
}

} // namespace gw_test
