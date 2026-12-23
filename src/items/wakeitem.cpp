#include "wakeitem.h"

#include "systemdconfig.h"

#include <QCoreApplication>

namespace gw {
namespace {
QString tr(const char *text) { return QCoreApplication::translate("gw::WakeItem", text); }

const QString kVendor = QStringLiteral("/usr/lib/systemd/system/");
const QString kAdmin = QStringLiteral("/etc/systemd/system/");
const QString kDropIn = QStringLiteral("99-groundwork-spread.conf");

// The daily and hourly maintenance timers that pile up after a wake, as
// seen on the owner's machine.
const QStringList kTimers = {
    QStringLiteral("backup-rpmdb"),     QStringLiteral("backup-sysconfig"), QStringLiteral("check-battery"),
    QStringLiteral("logrotate"),        QStringLiteral("packagekit-background"),
    QStringLiteral("snapper-cleanup"),  QStringLiteral("snapper-timeline"), QStringLiteral("unbound-anchor"),
};

// The system unit folders, lowest priority first (systemd.unit(5)).
const QStringList kUnitDirs = {kVendor, QStringLiteral("/usr/local/lib/systemd/system/"),
                               QStringLiteral("/run/systemd/system/"), kAdmin};

bool hasDelay(const CheckContext &context, const SystemdFiles &files)
{
    const QByteArray delay =
        systemdSettings(context, files.inReadingOrder(), {"RandomizedDelaySec"}).value("RandomizedDelaySec");
    return !delay.isEmpty() && delay != "0";
}

// systemctl enable links the timer into timers.target's wants folder.
bool switchedOn(const CheckContext &context, const QString &timer)
{
    const QString link = QStringLiteral("timers.target.wants/") + timer + QStringLiteral(".timer");
    return context.fileExists(kAdmin + link) || context.fileExists(kVendor + link);
}

QStringList timersWithoutDelay(const CheckContext &context, bool *anyFound)
{
    QStringList missing;
    for (const QString &timer : kTimers) {
        const SystemdFiles files = systemdFiles(context, kUnitDirs, timer + QStringLiteral(".timer"));
        if (files.main.isEmpty())
            continue;
        *anyFound = true;
        // A switched-off timer never runs, so it cannot pile up after a wake.
        if (switchedOn(context, timer) && !hasDelay(context, files))
            missing << timer;
    }
    return missing;
}
} // namespace

QString WakeItem::title() const { return tr("Calmer wake from hibernation"); }

QString WakeItem::applySentence() const
{
    return tr("Spreads out the maintenance jobs that were missed while the computer slept, so they "
              "no longer all start the moment it wakes.");
}

CheckResult WakeItem::check(const CheckContext &context) const
{
    bool found = false;
    const QStringList missing = timersWithoutDelay(context, &found);
    if (!found)
        return {CheckState::NotNeeded, tr("None of the maintenance jobs this spreads out were found.")};
    if (missing.isEmpty())
        return {CheckState::Done, {}};
    return {CheckState::NotDone, tr("Some maintenance jobs all start at once after a wake.")};
}

QList<Step> WakeItem::applySteps(const SystemIdentity &, const CheckContext &context) const
{
    bool found = false;
    const QStringList missing = timersWithoutDelay(context, &found);
    const QString label = tr("Spreading out the maintenance jobs");
    QStringList dirs;
    for (const QString &timer : missing)
        dirs << kAdmin + timer + QStringLiteral(".timer.d");
    QList<Step> steps = {makeDirectoriesStep(dirs, label)};
    for (const QString &dir : std::as_const(dirs))
        steps << writeFileStep(dir + QLatin1Char('/') + kDropIn,
                               "# Written by Groundwork: a calmer wake from hibernation. Remove this file to undo.\n"
                               "[Timer]\nRandomizedDelaySec=30min\n",
                               label);
    steps << Step{{QStringLiteral("systemctl"), QStringLiteral("daemon-reload")}, true, Step::Tool::Generic, label};
    return steps;
}

} // namespace gw
