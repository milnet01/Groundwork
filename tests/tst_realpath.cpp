// The folder rules the GitHub copy and network sharing both refuse by
// (GRND-0198): system folders, and hidden folders in the home folder.
#include "core/realpath.h"

#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

class TstRealPath : public QObject
{
    Q_OBJECT
private slots:
    void systemFolders_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<bool>("system");
        QTest::newRow("root") << "/" << true;
        QTest::newRow("etc") << "/etc" << true;
        QTest::newRow("below usr") << "/usr/share/x" << true;
        QTest::newRow("run") << "/run/user/1000" << true;
        QTest::newRow("a drive") << "/run/media/me/USB" << false;
        QTest::newRow("a name that only starts alike") << "/usrdata" << false;
        QTest::newRow("home") << "/home/me/Projects" << false;
        QTest::newRow("mnt") << "/mnt/data" << false;
    }
    void systemFolders()
    {
        QFETCH(QString, path);
        QFETCH(bool, system);
        QCOMPARE(gw::isSystemFolder(path), system);
    }

    void hiddenFoldersInTheHomeFolder()
    {
        QTemporaryDir dir;
        const QByteArray savedHome = qgetenv("HOME");
        qputenv("HOME", dir.path().toUtf8());
        const QString home = QDir::homePath();
        QVERIFY(gw::isInHiddenHomeFolder(home + QStringLiteral("/.ssh")));
        QVERIFY(gw::isInHiddenHomeFolder(home + QStringLiteral("/work/.git/x")));
        QVERIFY(!gw::isInHiddenHomeFolder(home + QStringLiteral("/Projects")));
        QVERIFY(!gw::isInHiddenHomeFolder(home));
        QVERIFY(!gw::isInHiddenHomeFolder(QStringLiteral("/mnt/data/.hidden")));
        qputenv("HOME", savedHome);
    }
};

QTEST_GUILESS_MAIN(TstRealPath)
#include "tst_realpath.moc"
