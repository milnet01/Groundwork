// The software sources zypper knows, read from their .repo files. Shared by
// every item that installs from a source of its own, Packman's among them,
// and by Carry.
#pragma once

#include "core/item.h"

#include <functional>

namespace gw {

// Where zypper keeps one .repo file per software source.
inline const QString kReposDir = QStringLiteral("/etc/zypp/repos.d");

// The alias of the first enabled repository whose baseurl line passes
// baseurlMatches; empty when there is none. With disabled set, a disabled
// one counts too, after any enabled one, and *disabled says which was found.
QString repositoryAlias(const CheckContext &context, const std::function<bool(const QString &)> &baseurlMatches,
                        bool *disabled = nullptr);

// A step switching on the repository a disabled match names, so adding it
// again never fails on the alias it already holds (GRND-0093); none when
// it is not disabled.
QList<Step> enablingSteps(const QString &alias, bool disabled, const QString &label);

// For an item's apply steps: the alias of the repository in
// /etc/zypp/repos.d whose baseurl contains urlPart (case-insensitive),
// enabled ones first, then disabled ones, and a step switching it on
// when it is off, labelled label. Empty, with no steps, when there is
// none; the item then adds its own.
QList<Step> usableRepository(const CheckContext &context, const QString &urlPart, const QString &label, QString *alias);

// A .repo file's yes for a switch such as enabled: 1, yes or true. The
// saved-setup reader reads the same (GRND-0171).
bool repoSwitchOn(const QString &value);

} // namespace gw
