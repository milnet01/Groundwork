// The arguments the wizard starts the Worker with.
#pragma once

#include <QString>
#include <QStringList>

namespace gw {

// prefix (tests use it), then --worker, the job's own arguments, and the
// language the Worker's messages are in (docs/reference/worker-interface.md).
inline QStringList workerCommandLine(const QStringList &prefix, const QStringList &job, const QString &language)
{
    return prefix + QStringList{QStringLiteral("--worker")} + job + QStringList{QStringLiteral("--lang"), language};
}

} // namespace gw
