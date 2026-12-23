// The Nice-to-have app items: Flathub apps against a fake flatpak, package
// items against a fake rpm, and the catalogue's whole shape.
#include "items/appitems.h"
#include "items/catalogue.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

// rpm -q with only package a installed: it exits with the number of
// packages it did not find.
const QByteArray kOnlyAInstalled = "n=0; shift; for p; do [ \"$p\" = a ] || n=$((n+1)); done; exit $n";

class TstAppItems : public QObject
{
    Q_OBJECT

    QTemporaryDir m_bin, m_root;
    QByteArray m_oldPath;

    void fake(const QString &name, const QByteArray &body)
    {
        QFile f(m_bin.filePath(name));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write("#!/bin/sh\n" + body + "\n");
        f.close();
        QVERIFY(f.setPermissions(f.permissions() | QFile::ExeOwner));
    }
    gw::CheckContext context() const { return gw::CheckContext(gw::FileReader(m_root.path())); }
    static gw::SystemIdentity tumbleweed() { return gw::parseOsRelease("ID=opensuse-tumbleweed\n"); }

private slots:
    void initTestCase()
    {
        m_oldPath = qgetenv("PATH");
        qputenv("PATH", m_bin.path().toUtf8());
    }
    void cleanupTestCase() { qputenv("PATH", m_oldPath); }

    void flathubAppStatesAndSteps()
    {
        const gw::FlathubAppItem app(QStringLiteral("app-x"), "X", "Installs X.", QStringLiteral("org.example.X"));
        fake(QStringLiteral("flatpak"), "[ \"$2\" = org.example.X ] && exit 0; exit 1");
        QCOMPARE(app.check(context()).state, gw::CheckState::Done);
        fake(QStringLiteral("flatpak"), "exit 1");
        QCOMPARE(app.check(context()).state, gw::CheckState::NotDone);
        QCOMPARE(app.dependsOn(), QStringList{"flathub"});
        const gw::FlathubAppItem native(QStringLiteral("app-y"), "Y", "Installs Y.", QStringLiteral("org.example.Y"),
                                        {QStringLiteral("y-native")});
        fake(QStringLiteral("rpm"), "[ \"$2\" = y-native ] && exit 0; exit 1");
        QCOMPARE(native.check(context()).state, gw::CheckState::Done);
        fake(QStringLiteral("rpm"), "exit 1");
        QCOMPARE(native.check(context()).state, gw::CheckState::NotDone);
        // Without Flatpak, an app installed the ordinary way is still done,
        // so it is not offered twice.
        QVERIFY(QFile::remove(m_bin.filePath(QStringLiteral("flatpak"))));
        fake(QStringLiteral("rpm"), "[ \"$2\" = y-native ] && exit 0; exit 1");
        QCOMPARE(native.check(context()).state, gw::CheckState::Done);
        fake(QStringLiteral("rpm"), "exit 1");
        QCOMPARE(native.check(context()).state, gw::CheckState::NotDone);
        const auto steps = app.applySteps(tumbleweed(), context());
        QCOMPARE(steps[0].argv, QStringList({"flatpak", "install", "-y", "--noninteractive", "--system", "flathub", "org.example.X"}));
    }

    void packageItemNeedsEveryPackage()
    {
        const gw::PackageItem item(QStringLiteral("dev-x"), "X", "Installs X.", {QStringLiteral("a"), QStringLiteral("b")});
        fake(QStringLiteral("rpm"), kOnlyAInstalled);
        QCOMPARE(item.check(context()).state, gw::CheckState::NotDone);
        fake(QStringLiteral("rpm"), "exit 0");
        QCOMPARE(item.check(context()).state, gw::CheckState::Done);
        QCOMPARE(item.applySteps(tumbleweed(), context())[0].argv, QStringList({"zypper", "-n", "install", "a", "b"}));
    }

    // GRND-0208: one rpm question for the whole list, not one per package.
    // rpm -q exits with the number of packages it did not find.
    void packageItemAsksRpmOnce()
    {
        const gw::PackageItem item(QStringLiteral("dev-z"), "Z", "Installs Z.",
                                   {QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")});
        const QString log = m_root.filePath(QStringLiteral("rpm-calls"));
        const QByteArray missing = "n=0; shift; for p; do case \"$p\" in a|b) ;; *) n=$((n+1));; esac; done; exit $n";
        fake(QStringLiteral("rpm"), "echo \"$*\" >> '" + log.toUtf8() + "'; " + missing);
        QCOMPARE(item.check(context()).state, gw::CheckState::NotDone);
        QFile calls(log);
        QVERIFY(calls.open(QIODevice::ReadOnly));
        QCOMPARE(calls.readAll(), QByteArray("-q a b c\n"));
        QVERIFY(calls.remove());
    }

    // GRND-0081: a package Leap lacks is neither installed nor needed there.
    void packageItemLeavesOutRollingOnlyPackagesOnLeap()
    {
        const gw::PackageItem item(QStringLiteral("dev-y"), "Y", "Installs Y.", {QStringLiteral("a")},
                                   {QStringLiteral("r")});
        const gw::SystemIdentity leap = gw::parseOsRelease("ID=opensuse-leap\nVERSION_ID=16.0\n");
        QCOMPARE(item.applySteps(tumbleweed(), context())[0].argv, QStringList({"zypper", "-n", "install", "a", "r"}));
        QCOMPARE(item.applySteps(leap, context())[0].argv, QStringList({"zypper", "-n", "install", "a"}));
        fake(QStringLiteral("rpm"), kOnlyAInstalled);
        QVERIFY(QDir().mkpath(m_root.filePath(QStringLiteral("etc"))));
        QFile release(m_root.filePath(QStringLiteral("etc/os-release")));
        QVERIFY(release.open(QIODevice::WriteOnly | QIODevice::Truncate));
        release.write("ID=opensuse-tumbleweed\n");
        release.close();
        QCOMPARE(item.check(context()).state, gw::CheckState::NotDone);
        QVERIFY(release.open(QIODevice::WriteOnly | QIODevice::Truncate));
        release.write("ID=opensuse-leap\nVERSION_ID=16.0\n");
        release.close();
        QCOMPARE(item.check(context()).state, gw::CheckState::Done);
        QVERIFY(release.remove());
    }

    void catalogueShape()
    {
        const auto &all = gw::catalogue();
        QVERIFY(all.orderProblems().isEmpty());
        // Every Flathub app comes after the Flathub item and needs it.
        for (const char *id : {"app-chrome", "app-brave", "app-vlc", "app-discord", "app-zoom", "app-spotify",
                               "game-steam", "game-bottles", "dev-vscodium", "backup-deja-dup"}) {
            const gw::Item *item = all.find(QLatin1String(id));
            QVERIFY2(item, id);
            QVERIFY(item->dependsOn().contains(QStringLiteral("flathub")));
            QCOMPARE(item->level(), gw::Level::NiceToHave);
        }
        // Nice-to-have items never start switched on (S1, S4).
        gw::CheckResults notDone;
        for (const gw::Item *item : all.items())
            notDone.insert(item->id(), {gw::CheckState::NotDone, {}});
        for (const QString &id : all.defaultSelection(notDone))
            QVERIFY2(all.find(id)->level() == gw::Level::Essentials, qPrintable(id));
        // Ants Terminal includes tree-sitter (GRND-0081).
        QCOMPARE(all.find(QStringLiteral("ants-terminal"))->includes(), QStringList{"dev-tree-sitter"});
        for (const char *id : {"dev-claude-tools", "dev-osc", "dev-tree-sitter"})
            QVERIFY2(all.find(QLatin1String(id)) && all.find(QLatin1String(id))->installsPackages(), id);
        // These install a package when it is missing, so they wait for the
        // system update like every other installing item (design, The levels).
        for (const char *id : {"firewall", "firmware-updates", "memory-protection", "snapshots", "ssh"})
            QVERIFY2(all.find(QLatin1String(id))
                         && all.dependencies(*all.find(QLatin1String(id))).contains(QStringLiteral("system-update")),
                     id);
        // Ids are unique.
        QSet<QString> ids;
        for (const gw::Item *item : all.items())
            QVERIFY2(!ids.contains(item->id()) && (ids.insert(item->id()), true), qPrintable(item->id()));
    }
    // GRND-0222 (V-234): without Flatpak, and the app not installed the
    // ordinary way, the row says Flatpak is missing.
    void aMissingFlatpakIsSaid()
    {
        const gw::FlathubAppItem app(QStringLiteral("app-x"), "X", "Installs X.", QStringLiteral("org.example.X"));
        QFile::remove(m_bin.filePath(QStringLiteral("flatpak")));
        fake(QStringLiteral("rpm"), "exit 1");
        const gw::CheckResult r = app.check(context());
        QCOMPARE(r.state, gw::CheckState::NotDone);
        QCOMPARE(r.detail, QStringLiteral("Flatpak is not installed."));
    }

    // GRND-0222 (V-235): without rpm, whether the packages are here cannot
    // be told.
    void aMissingRpmCouldNotTell()
    {
        QFile::remove(m_bin.filePath(QStringLiteral("rpm")));
        const gw::PackageItem item(QStringLiteral("pkg-x"), "X", "Installs X.", {QStringLiteral("a")});
        QCOMPARE(item.check(context()).state, gw::CheckState::CouldNotTell);
    }
};

QTEST_GUILESS_MAIN(TstAppItems)
#include "tst_appitems.moc"
