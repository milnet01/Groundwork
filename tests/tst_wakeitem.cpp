// The calmer wake from hibernation (GRND-0055), against a fixture root
// holding the maintenance timers' unit files and drop-ins.
#include "items/wakeitem.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class TstWakeItem : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_root;

    void write(const QString &path, const QByteArray &text)
    {
        const QString full = m_root->filePath(path);
        QVERIFY(QDir().mkpath(QFileInfo(full).path()));
        QFile f(full);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(text);
    }
    // A timer is switched on unless on is false, as systemctl enable does.
    void timer(const QString &name, const QByteArray &timerSection, bool on = true)
    {
        write(QStringLiteral("usr/lib/systemd/system/%1.timer").arg(name),
              "[Unit]\nDescription=x\n\n[Timer]\n" + timerSection + "\n[Install]\nWantedBy=timers.target\n");
        if (on)
            write(QStringLiteral("etc/systemd/system/timers.target.wants/%1.timer").arg(name), {});
    }
    gw::CheckContext context() const { return gw::CheckContext(gw::FileReader(m_root->path())); }
    gw::CheckState state() const { return gw::WakeItem().check(context()).state; }

private slots:
    void init() { m_root = std::make_unique<QTemporaryDir>(); }

    void notNeededWithoutAnyOfTheTimers()
    {
        timer(QStringLiteral("fstrim"), "OnCalendar=weekly\n");
        QCOMPARE(state(), gw::CheckState::NotNeeded);
    }

    // A timer the system maker switched on, by a link under /usr/lib, runs
    // too, so it needs the delay.
    void aTimerSwitchedOnByTheSystemMakerCounts()
    {
        timer(QStringLiteral("logrotate"), "OnCalendar=daily\n", false);
        QCOMPARE(state(), gw::CheckState::Done); // off: it cannot pile up
        write(QStringLiteral("usr/lib/systemd/system/timers.target.wants/logrotate.timer"), {});
        QCOMPARE(state(), gw::CheckState::NotDone);
    }

    // A delay in the unit file or in a drop-in counts; a later 0 cancels it.
    void doneOnlyWhenEveryTimerFoundHasADelay()
    {
        timer(QStringLiteral("backup-rpmdb"), "OnCalendar=daily\nRandomizedDelaySec=2h\nPersistent=true\n");
        timer(QStringLiteral("snapper-timeline"), "OnCalendar=hourly\n");
        QCOMPARE(state(), gw::CheckState::NotDone);
        write(QStringLiteral("etc/systemd/system/snapper-timeline.timer.d/50-mine.conf"),
              "[Timer]\nRandomizedDelaySec=10min\n");
        QCOMPARE(state(), gw::CheckState::Done);
        write(QStringLiteral("etc/systemd/system/backup-rpmdb.timer.d/90-off.conf"), "[Timer]\nRandomizedDelaySec=0\n");
        QCOMPARE(state(), gw::CheckState::NotDone);
    }

    // GRND-0167: systemd allows spaces around "=", and reads drop-ins under
    // /run as well as /etc and /usr/lib.
    void aDelayWithSpacesOrUnderRunCounts()
    {
        timer(QStringLiteral("snapper-timeline"), "OnCalendar=hourly\n");
        write(QStringLiteral("etc/systemd/system/snapper-timeline.timer.d/50-mine.conf"),
              "[Timer]\nRandomizedDelaySec = 10min\n");
        QCOMPARE(state(), gw::CheckState::Done);
        QVERIFY(QFile::remove(m_root->filePath(QStringLiteral("etc/systemd/system/snapper-timeline.timer.d/50-mine.conf"))));
        QCOMPARE(state(), gw::CheckState::NotDone);
        write(QStringLiteral("run/systemd/system/snapper-timeline.timer.d/50-mine.conf"), "[Timer]\nRandomizedDelaySec=10min\n");
        QCOMPARE(state(), gw::CheckState::Done);
    }

    // A switched-off timer never runs, so it cannot pile up after a wake
    // (user's machine, packagekit-background, 2026-10-29).
    void aSwitchedOffTimerIsNotCounted()
    {
        timer(QStringLiteral("backup-rpmdb"), "OnCalendar=daily\nRandomizedDelaySec=2h\n");
        timer(QStringLiteral("packagekit-background"), "OnCalendar=daily\n", false);
        QCOMPARE(state(), gw::CheckState::Done);
    }

    // Only the timers without a delay get one, so a longer delay the
    // distribution ships is never shortened.
    void applyingSpreadsOnlyTheTimersWithoutADelay()
    {
        timer(QStringLiteral("backup-rpmdb"), "OnCalendar=daily\nRandomizedDelaySec=2h\nPersistent=true\n");
        timer(QStringLiteral("snapper-timeline"), "OnCalendar=hourly\n");
        timer(QStringLiteral("unbound-anchor"), "OnCalendar=daily\nPersistent=true\n");
        const QList<gw::Step> steps = gw::WakeItem().applySteps({}, context());
        QCOMPARE(steps.size(), 4);
        QCOMPARE(steps[0].argv,
                 (QStringList{QStringLiteral("mkdir"), QStringLiteral("-p"),
                              QStringLiteral("/etc/systemd/system/snapper-timeline.timer.d"),
                              QStringLiteral("/etc/systemd/system/unbound-anchor.timer.d")}));
        QCOMPARE(steps[1].argv.value(1),
                 QStringLiteral("of=/etc/systemd/system/snapper-timeline.timer.d/99-groundwork-spread.conf"));
        QCOMPARE(steps[2].argv.value(1),
                 QStringLiteral("of=/etc/systemd/system/unbound-anchor.timer.d/99-groundwork-spread.conf"));
        QVERIFY(steps[1].input.contains("\n[Timer]\nRandomizedDelaySec=30min\n"));
        QCOMPARE(steps[3].argv, (QStringList{QStringLiteral("systemctl"), QStringLiteral("daemon-reload")}));
        for (const gw::Step &s : steps)
            QVERIFY(s.needsRoot);
    }
    // GRND-0222 (V-231): a timer file under /etc replaces the system's, and a
    // drop-in under /etc replaces the system's drop-in of the same name.
    void aChangedTimerOrSameNamedDropInReplacesTheSystems()
    {
        timer(QStringLiteral("snapper-timeline"), "OnCalendar=hourly\nRandomizedDelaySec=10min\n");
        QCOMPARE(state(), gw::CheckState::Done);
        write(QStringLiteral("etc/systemd/system/snapper-timeline.timer"), "[Timer]\nOnCalendar=hourly\n");
        QCOMPARE(state(), gw::CheckState::NotDone);

        timer(QStringLiteral("logrotate"), "OnCalendar=daily\n");
        write(QStringLiteral("etc/systemd/system/snapper-timeline.timer"), "[Timer]\nRandomizedDelaySec=10min\n");
        write(QStringLiteral("usr/lib/systemd/system/logrotate.timer.d/50-delay.conf"), "[Timer]\nRandomizedDelaySec=1h\n");
        QCOMPARE(state(), gw::CheckState::Done);
        write(QStringLiteral("etc/systemd/system/logrotate.timer.d/50-delay.conf"), "[Timer]\n");
        QCOMPARE(state(), gw::CheckState::NotDone);
    }
};

QTEST_MAIN(TstWakeItem)
#include "tst_wakeitem.moc"
