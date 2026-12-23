// Reading a systemd configuration as systemd does, for the items that check
// one: the wake timers, the system log and the sleep settings.
#pragma once

#include "core/item.h"

#include <QMap>

namespace gw {

// The files systemd reads for the configuration called name: the main file
// from the highest-priority folder holding one, then the drop-ins in
// <name>.d/ in file-name order, where one in a higher folder replaces a
// drop-in of the same name (systemd.unit(5), systemd.syntax(7)).
struct SystemdFiles
{
    QString main; // empty when no folder holds one
    QStringList dropIns;
    QStringList inReadingOrder() const;
};

// dirs run lowest priority first, each ending in '/'.
SystemdFiles systemdFiles(const CheckContext &context, const QStringList &dirs, const QString &name);

// The last value files give each of keys. systemd allows spaces around "=".
QMap<QByteArray, QByteArray> systemdSettings(const CheckContext &context, const QStringList &files,
                                             const QList<QByteArray> &keys);

} // namespace gw
