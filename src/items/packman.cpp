#include "packman.h"

#include "repositories.h"

#include <QCoreApplication>

namespace gw {
namespace {

const QString kAlias = QStringLiteral("packman");
const QString kMirror = QStringLiteral("https://ftp.gwdg.de/pub/linux/misc/packman/suse/");

bool isFullPackman(const QString &line)
{
    return line.contains(QLatin1String("packman"), Qt::CaseInsensitive)
        && !line.contains(QLatin1String("/Essentials"), Qt::CaseInsensitive);
}

} // namespace

QString packmanAlias(const CheckContext &context) { return repositoryAlias(context, isFullPackman); }

QList<Step> packmanSteps(const SystemIdentity &system, const CheckContext &context, QString *alias)
{
    bool disabled = false;
    *alias = repositoryAlias(context, isFullPackman, &disabled);
    QList<Step> steps =
        enablingSteps(*alias, disabled, QCoreApplication::translate("gw::Packman", "Switching on the Packman software source"));
    if (alias->isEmpty()) {
        *alias = kAlias;
        QString tree;
        if (system.id == QLatin1String("opensuse-slowroll"))
            tree = QStringLiteral("openSUSE_Slowroll");
        else if (system.family == SystemIdentity::Family::Leap)
            tree = QStringLiteral("openSUSE_Leap_$releasever"); // zypper expands it
        else
            tree = QStringLiteral("openSUSE_Tumbleweed");
        steps.append({{QStringLiteral("zypper"), QStringLiteral("-n"), QStringLiteral("addrepo"),
                       QStringLiteral("-cfp"), QStringLiteral("90"),
                       kMirror + tree + QLatin1Char('/'), *alias},
                      true, Step::Tool::Zypper, QCoreApplication::translate("gw::Packman", "Adding the Packman software source")});
    }
    steps.append({{QStringLiteral("zypper"), QStringLiteral("-n"),
                   QStringLiteral("--gpg-auto-import-keys"), QStringLiteral("refresh"), *alias},
                  true, Step::Tool::Zypper, QCoreApplication::translate("gw::Packman", "Reading Packman's software list")});
    return steps;
}

} // namespace gw
