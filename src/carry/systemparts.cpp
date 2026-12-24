// System-wide settings in a saved setup (GRND-0073;
// docs/specs/GRND-0073-system-settings.md): which are offered, and what of a
// saved file may reach a root command. This is a trust boundary: the file may
// have been edited, and restoring writes to /etc as root.
#include "carry.h"

#include "core/folderlist.h"
#include "core/realpath.h"
#include "core/translations.h"
#include "items/networksharesitem.h"
#include "items/service.h"

#include <QCoreApplication>
#include <QDir>
#include <QRegularExpression>

namespace gw {
namespace {

bool isTrue(const QString &value)
{
    const QString lower = value.toLower();
    return lower == QLatin1String("yes") || lower == QLatin1String("true") || lower == QLatin1String("1");
}

bool isFalse(const QString &value)
{
    const QString lower = value.toLower();
    return lower == QLatin1String("no") || lower == QLatin1String("false") || lower == QLatin1String("0");
}

// A section of smb.conf, with only what decides whether it travels.
struct ShareSection
{
    QString name, path;
    bool guestOk = false;
    bool write = false;
    QString limit; // a setting keeping it to some people or computers, or switching it off
};

QList<ShareSection> readShareSections(const QByteArray &smbConf)
{
    QList<ShareSection> sections;
    for (const QString &raw : QString::fromUtf8(smbConf).split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char(';')))
            continue;
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            ShareSection section;
            section.name = line.mid(1, line.size() - 2).trimmed();
            sections.append(section);
            continue;
        }
        if (sections.isEmpty())
            continue;
        const QString key = line.section(QLatin1Char('='), 0, 0).trimmed().toLower();
        const QString value = line.section(QLatin1Char('='), 1).trimmed();
        ShareSection &section = sections.last();
        // Samba takes each setting under more than one name.
        if (key == QLatin1String("path") || key == QLatin1String("directory"))
            section.path = NetworkSharesItem::sharePath(value);
        else if (key == QLatin1String("guest ok") || key == QLatin1String("public"))
            section.guestOk = isTrue(value);
        // One setting under two names: the last line decides, as testparm
        // reads it (GRND-0132).
        else if (key == QLatin1String("read only"))
            section.write = isFalse(value);
        else if (key == QLatin1String("writable") || key == QLatin1String("writeable") || key == QLatin1String("write ok"))
            section.write = isTrue(value);
        else if (key == QLatin1String("valid users") || key == QLatin1String("invalid users")
                 || key == QLatin1String("hosts allow") || key == QLatin1String("hosts deny")
                 || key == QLatin1String("read list") || key == QLatin1String("write list")
                 || key == QLatin1String("admin users") || (key == QLatin1String("available") && isFalse(value)))
            section.limit = key;
    }
    return sections;
}

} // namespace

std::optional<SystemPart> systemPartNamed(const QString &kind)
{
    if (kind == QLatin1String("firewall"))
        return SystemPart{kind, kFirewallPart, QStringLiteral("Firewall"), QStringLiteral("/etc/firewalld"), false};
    if (kind == QLatin1String("printers"))
        return SystemPart{kind, kPrintersPart, QStringLiteral("Printers"), QStringLiteral("/etc/cups"), true};
    return std::nullopt;
}

QString shownPartName(const QString &partPath)
{
    if (partPath == kFirewallPart)
        return QCoreApplication::translate("gw::Carry", "Firewall");
    return QCoreApplication::translate("gw::Carry", "Printers");
}

bool isSystemMember(const QString &name, const QString &partPath)
{
    static const QRegularExpression firewall(
        QStringLiteral(R"(\A\.groundwork-system/firewall/(?:firewalld\.conf|(?:%1)/[A-Za-z0-9_.+-]+\.xml)\z)")
            .arg(kFirewallFolders.join(QLatin1Char('|'))));
    static const QRegularExpression printers(
        QStringLiteral(R"(\A\.groundwork-system/printers/(?:printers\.conf|classes\.conf|ppd/[A-Za-z0-9_.+-]+\.ppd)\z)"));
    if (partPath == kFirewallPart)
        return firewall.match(name).hasMatch();
    return partPath == kPrintersPart && printers.match(name).hasMatch();
}

QStringList findSystemFilesArguments(const SystemPart &part)
{
    return {QStringLiteral("find"), part.source, QStringLiteral("-type"), QStringLiteral("f"), QStringLiteral("-printf"),
            QStringLiteral("%P\n")};
}

QStringList saveableSystemFiles(const SystemPart &part, const QStringList &found)
{
    QStringList files;
    for (const QString &file : found) {
        if (isSystemMember(part.path + QLatin1Char('/') + file, part.path))
            files << file;
    }
    return files;
}

QStringList createSystemArguments(const SystemPart &part, const QString &archive)
{
    return {QStringLiteral("tar"), QStringLiteral("--create"), QStringLiteral("--format=posix"),
            QStringLiteral("--ignore-failed-read"), QStringLiteral("--file"), archive, QStringLiteral("-C"), part.source,
            QStringLiteral("--transform=s,^,") + part.path + QStringLiteral("/,"), QStringLiteral("--verbatim-files-from"),
            QStringLiteral("--null"), QStringLiteral("--files-from=-")};
}

SystemMembers systemMembers(const CheckContext &context, const QString &file, const QString &partPath)
{
    SystemMembers result;
    const QStringList tar = QStringList{QStringLiteral("tar")} + listArguments(file);
    const CommandResult names = context.run(tar, kCarryTimeoutMs, kMemberListCap);
    const CommandResult verbose = context.run(tar + QStringList{QStringLiteral("--verbose")}, kCarryTimeoutMs, kMemberListCap);
    const QStringList members = QString::fromUtf8(names.out).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    const QStringList kinds = QString::fromUtf8(verbose.out).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    // The two lines of one member say its name and its type: anything else
    // and neither can be trusted.
    if (!names.ok() || !verbose.ok() || members.size() != kinds.size()) {
        result.problem = QCoreApplication::translate("gw::Carry", "The saved file could not be read.");
        return result;
    }
    QStringList files;
    qint64 bytes = 0;
    const QString under = partPath + QLatin1Char('/');
    for (qsizetype i = 0; i < members.size(); ++i) {
        const QString &member = members[i];
        if (member != partPath && !member.startsWith(under))
            continue;
        QString folder = member;
        while (folder.endsWith(QLatin1Char('/')))
            folder.chop(1);
        const bool partFolder = folder == partPath
            || (partPath == kFirewallPart && folder.startsWith(under) && kFirewallFolders.contains(folder.mid(under.size())))
            || (partPath == kPrintersPart && folder == under + QLatin1String("ppd"));
        if (kinds[i].startsWith(QLatin1Char('d')) && partFolder)
            continue; // made from a fixed list, never extracted
        if (!kinds[i].startsWith(QLatin1Char('-')) || !isSystemMember(member, partPath)) {
            result.problem = QCoreApplication::translate("gw::Carry", "The saved file holds %1, which Groundwork will not "
                                                                      "restore, so this part was left alone.")
                                 .arg(shownFromFile(member));
            return result;
        }
        // The size is the third field of a verbose line (GRND-0139).
        bool sized = false;
        bytes += kinds[i].simplified().section(QLatin1Char(' '), 2, 2).toLongLong(&sized);
        if (!sized || bytes > kSystemPartAllowance) {
            result.problem = QCoreApplication::translate("gw::Carry", "This part of the saved file is larger than "
                                                                      "Groundwork allows, so it was left alone.");
            return result;
        }
        files << member;
    }
    result.files = files;
    return result;
}

bool isCarriedMount(const CarriedMount &mount)
{
    static const QRegularExpression source(
        QStringLiteral(R"(\A(?:UUID=|LABEL=|/dev/disk/by-uuid/|/dev/disk/by-label/)(?!\.{1,2}\z)[^\x00-\x20\x7f/\\]+\z)"));
    static const QRegularExpression point(QStringLiteral(R"(\A/[^\x00-\x20\x7f\\]+\z)"));
    static const QRegularExpression options(QStringLiteral(R"(\A[A-Za-z0-9_,=.:+-]*\z)"));
    if (!source.match(mount.source).hasMatch() || !point.match(mount.point).hasMatch()
        || mount.point != QDir::cleanPath(mount.point) || !options.match(mount.options).hasMatch())
        return false;
    for (const char *dir : {"/bin", "/boot", "/dev", "/etc", "/home", "/lib", "/lib64", "/opt", "/proc", "/root", "/run",
                            "/sbin", "/srv", "/sys", "/tmp", "/usr", "/var"}) {
        if (isAtOrBelow(mount.point, QLatin1String(dir)))
            return false;
    }
    // mount runs a helper named after the type, and a fuse type's runs a
    // command as root, so only a local drive's types travel (GRND-0124).
    static const QStringList localTypes{
        QStringLiteral("auto"), QStringLiteral("btrfs"), QStringLiteral("exfat"), QStringLiteral("ext2"),
        QStringLiteral("ext3"), QStringLiteral("ext4"), QStringLiteral("f2fs"), QStringLiteral("jfs"),
        QStringLiteral("ntfs"), QStringLiteral("ntfs3"), QStringLiteral("ntfs-3g"), QStringLiteral("udf"),
        QStringLiteral("vfat"), QStringLiteral("xfs")};
    if (!localTypes.contains(mount.fstype))
        return false;
    // "auto" may mount a btrfs sub-volume too, so any type with one stays.
    const QString lower = mount.options.toLower();
    if (lower.contains(QLatin1String("subvol")))
        return false;
    return !lower.contains(QLatin1String("password")) && !lower.contains(QLatin1String("credentials"))
           && !lower.contains(QLatin1String("user=")) && !lower.contains(QLatin1String("helper"));
}

QList<CarriedMount> carriedMounts(const QByteArray &fstabText)
{
    QList<CarriedMount> mounts;
    for (const QString &line : QString::fromUtf8(fstabText).split(QLatin1Char('\n'))) {
        const QStringList fields = line.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (fields.size() < 4 || fields[0].startsWith(QLatin1Char('#')))
            continue;
        const CarriedMount mount{fields[0], fields[1], fields[2], fields[3]};
        if (isCarriedMount(mount))
            mounts << mount;
    }
    return mounts;
}

FoundShares carriedShares(const QByteArray &smbConf, const QString &currentValue)
{
    FoundShares found;
    const NetworkSharesItem rules;
    auto add = [&](const QString &path, bool write) {
        if (std::none_of(found.shares.cbegin(), found.shares.cend(), [&](const CarriedShare &s) { return s.path == path; }))
            found.shares.append({path, write});
    };
    for (const QList<ListedFolder> folders = parseFolderList(currentValue).value_or(QList<ListedFolder>{});
         const ListedFolder &folder : folders) {
        if (rules.whyRefused(folder.path).isEmpty())
            add(folder.path, folder.write);
    }
    for (const QList<ShareSection> sections = readShareSections(smbConf); const ShareSection &section : sections) {
        if (NetworkSharesItem::isReservedName(section.name) || section.path.isEmpty())
            continue;
        if (!section.guestOk) {
            found.notCarried << QCoreApplication::translate("gw::Carry", "%1 is not carried: it asks for a password.")
                                    .arg(shownFromFile(section.name));
        } else if (!section.limit.isEmpty()) {
            // Only the path and write flag would travel, so the share
            // would open to everyone (GRND-0133).
            found.notCarried << QCoreApplication::translate("gw::Carry", "%1 is not carried: it has a setting “%2” "
                                                                         "that Groundwork cannot carry.")
                                    .arg(shownFromFile(section.name), section.limit);
        } else if (const QString why = rules.whyRefused(section.path); !why.isEmpty()) {
            found.notCarried << QCoreApplication::translate("gw::Carry", "%1 is not carried: %2")
                                    .arg(shownFromFile(section.name), why);
        } else {
            add(section.path, section.write);
        }
    }
    return found;
}

void gatherSystem(const CheckContext &context, Gathered *into)
{
    into->firewallFound = readService(context, QStringLiteral("firewalld")).found;
    if (const CommandResult lpstat = context.run({QStringLiteral("lpstat"), QStringLiteral("-e")}); lpstat.ok())
        into->printers = QString::fromUtf8(lpstat.out).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    if (const std::optional<QByteArray> fstab = context.readFile(QStringLiteral("/etc/fstab")))
        into->mounts = carriedMounts(*fstab);
    const FoundShares shares = carriedShares(context.readFile(QStringLiteral("/etc/samba/smb.conf")).value_or(QByteArray()),
                                             NetworkSharesItem::sharedFolders(context));
    into->shares = shares.shares;
    into->sharesNotCarried = shares.notCarried;
}

} // namespace gw
