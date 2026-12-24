// Carry (GRND-0078; docs/specs/GRND-0078-saved-setup-file.md): gathering a
// setup, and writing and reading the saved file's manifest. Like Items, it
// names commands and runs nothing itself (docs/design.md, What may depend
// on what).
#pragma once

#include "core/selection.h"

#include <QByteArray>
#include <QDate>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

namespace gw {

// A value that failed a check, as a page or a marker may show it: without
// control or direction characters an edited file could hold.
QString shownFromFile(const QString &value);

// The manifest's own name, in the state folder and in the archive (spec 4.6).
inline const QString kManifestName = QStringLiteral("groundwork-setup.json");
constexpr int kSetupFormat = 1;
// A settings row bigger than this starts switched off (spec 4.4).
constexpr qint64 kLargeSettings = qint64(100) << 20;
// The largest file vfat holds (spec 4.5, INV-9).
constexpr qint64 kVfatLimit = (qint64(4) << 30) - 1;
// Room the save check adds for the manifest and the archive's end (spec 4.5).
constexpr qint64 kSetupFileExtra = qint64(1) << 20;
// How much of tar's member list and of the manifest readSetupFile reads,
// so a crafted file cannot fill memory before it is checked (GRND-0089).
constexpr qint64 kMemberListCap = qint64(64) << 20;
constexpr qint64 kManifestCap = qint64(16) << 20;
// Under these only the system parts live in the file (GRND-0073 spec 4.1).
inline const QString kSystemPartsFolder = QStringLiteral(".groundwork-system");
inline const QString kFirewallPart = QStringLiteral(".groundwork-system/firewall");
inline const QString kPrintersPart = QStringLiteral(".groundwork-system/printers");
// What the save check adds for a part it cannot size before the password.
// The time allowed a command over a whole home or a whole saved file: du
// over a home, rpm over hundreds of names, tar over a large file.
constexpr int kCarryTimeoutMs = 10 * 60 * 1000;
// The firewall's folders under /etc/firewalld that a saved setup carries.
inline const QStringList kFirewallFolders{QStringLiteral("zones"), QStringLiteral("services"),
                                          QStringLiteral("policies"), QStringLiteral("ipsets")};
constexpr qint64 kSystemPartAllowance = qint64(16) << 20;

struct FlatpakApp
{
    QString app, remote, installation; // installation: "system" or "user"
    bool operator==(const FlatpakApp &) const = default;
};

struct ZypperSource
{
    QString alias, name, baseurl, gpgkey; // gpgkey empty: none
    int priority = 99;
    bool enabled = true, autorefresh = false, gpgcheck = true;
    bool operator==(const ZypperSource &) const = default;
};

struct FlatpakRemote
{
    QString name, url, installation;
    bool operator==(const FlatpakRemote &) const = default;
};

struct SettingsRow
{
    QString name;
    QStringList paths; // relative to the home folder
    bool secret = false;
    qint64 bytes = 0; // -1: unknown, du gave no size (spec 4.4)
    bool operator==(const SettingsRow &) const = default;
};

// A drive's line of /etc/fstab, kept for a new install (GRND-0073 spec 4.3).
struct CarriedMount
{
    QString source, point, fstype, options;
    bool operator==(const CarriedMount &) const = default;
};

// A shared folder, and whether others may add files (GRND-0073 spec 4.4).
struct CarriedShare
{
    QString path;
    bool write = false;
    bool operator==(const CarriedShare &) const = default;
};

struct Manifest
{
    int format = kSetupFormat;
    QString created, groundwork, systemId, systemVersion;
    QStringList items, packages;
    QList<FlatpakApp> flatpaks;
    QList<ZypperSource> zypperSources;
    QList<FlatpakRemote> flatpakRemotes;
    QList<SettingsRow> settings;
    // The firewall and printers: settings rows in the file, under paths only
    // these use, so an older Groundwork still reads it (GRND-0073 spec 4.1).
    QList<SettingsRow> systemParts;
    QList<CarriedMount> mounts;
    QList<CarriedShare> shares;
    bool operator==(const Manifest &) const = default;
};

// § 4.7's patterns (INV-10): a package name or item id; a Flatpak app id;
// a remote's name or a source's alias; a URL.
bool isPackageName(const QString &text);
bool isFlatpakAppId(const QString &text);
bool isAlias(const QString &text);
bool isSourceUrl(const QString &text);
// A source's gpgkey: one URL, https only (spec 4.7).
bool isKeyUrl(const QString &text);

// INV-3: relative, no "..", starts with ".", and not .cache, .local or
// .var alone.
bool isSettingsPath(const QString &path);

// Groundwork's done items that are not preparations (spec 4.1, INV-8).
QStringList gatherItems(const Catalogue &catalogue, const CheckResults &results);

// The names of the i+ rows of zypper search's table (spec 4.2, INV-7).
QStringList askedForPackages(const QByteArray &zypperOut);
QList<FlatpakApp> parseFlatpakApps(const QByteArray &flatpakOut);
// Every remote but flathub, with a URL the reader would take.
QList<FlatpakRemote> parseFlatpakRemotes(const QByteArray &flatpakOut);
// The sources one .repo file holds; nothing when it cannot be parsed.
std::optional<QList<ZypperSource>> parseRepoFile(const QByteArray &text);
// True for one of the distribution's own trees, which a fresh install adds
// (spec 4.3, INV-6).
bool isDistributionSource(const QString &baseurl);

// What the carry job's first page shows, gathered without root. A problem
// is plain words for a group that "couldn't tell".
struct Gathered
{
    QStringList packages;
    QString packagesProblem;
    QList<FlatpakApp> flatpaks;
    QString flatpaksProblem;
    QList<ZypperSource> zypperSources;
    QStringList unreadableRepos; // file names
    QStringList uncarriedSources; // plain words, one per source the reader would refuse
    QList<FlatpakRemote> flatpakRemotes;
    QString remotesProblem;
    QList<SettingsRow> settings;
    // System-wide settings (GRND-0073 spec 4.2).
    bool firewallFound = false;
    QStringList printers;
    QList<CarriedMount> mounts;
    QList<CarriedShare> shares;
    QStringList sharesNotCarried; // plain words, one per share left behind
};

// The candidate entries (spec 4.4), relative to the home folder, as named
// rows: an app's entries together, secrets marked, sizes not yet read.
// The table is settingsgroups.cpp.
QList<SettingsRow> groupSettings(const QStringList &entries);

// Programs and sources, read through context (its root holds /etc).
void gatherPrograms(const CheckContext &context, Gathered *into);
void gatherSources(const CheckContext &context, Gathered *into);
// The settings rows for the home folder, an absolute path read through
// context, sized with du (spec 4.4).
QList<SettingsRow> gatherSettings(const CheckContext &context, const QString &home);
// The system-wide settings, with no password (GRND-0073 spec 4.2, INV-1).
void gatherSystem(const CheckContext &context, Gathered *into);
// All of the above: programs, sources and system settings read through
// system, the settings rows of home read through user.
Gathered gatherSetup(const CheckContext &system, const CheckContext &user, const QString &home);
// Whether a row starts switched on (spec 4.4, INV-2): not when its size
// is unknown.
bool startsOn(const SettingsRow &row);

// Why Save is unavailable for this many bytes in this folder; empty when
// it is available (spec 4.5, INV-9). Negative bytes: a size is unknown.
QString saveProblem(qint64 bytes, qint64 freeBytes, const QString &fstype);
struct FolderSpace
{
    qint64 freeBytes = -1; // -1: unknown
    QString fstype;
};
FolderSpace readFolderSpace(const CheckContext &context, const QString &dir);

// groundwork-setup-<hostname>-<YYYY-MM-DD>.tar
QString setupFileName(const QString &hostname, const QDate &date);

QJsonObject manifestJson(const Manifest &manifest);
// Refuses the whole manifest with a reason, or skips single entries,
// saying why in skipped (spec 4.7).
std::optional<Manifest> readManifest(const QJsonObject &json, QString *why, QStringList *skipped);
std::optional<Manifest> readManifest(const QByteArray &json, QString *why, QStringList *skipped);

// Plain words saying why an archive's members do not match its manifest;
// empty when they do: the manifest once, every member a safe path under a
// listed setting, every listed path present (INV-3, INV-5).
QString membersProblem(const QStringList &members, const Manifest &manifest);

// tar's arguments to write and list a saved file (spec 4.5). The settings
// paths go on standard input, NUL-separated.
QStringList createArguments(const QString &partial, const QString &stateDir, const QString &home);
QByteArray createInput(const Manifest &manifest);
QStringList listArguments(const QString &file);

// The names of the settings holding a file or folder under home that this
// user cannot read, which tar leaves out (GRND-0085).
QStringList unreadableSettings(const Manifest &manifest, const QString &home);
// The manifest less every settings path this user cannot read itself, for
// which tar writes no member, and less any row left with no path.
Manifest withoutUnreadablePaths(const Manifest &manifest, const QString &home);

// Reads a saved file with tar (spec 4.7).
std::optional<Manifest> readSetupFile(const CheckContext &context, const QString &file, QString *why,
                                      QStringList *skipped);

// The two parts read as root at Save (GRND-0073 spec 4.5): their kind in the
// choices file, their row's path and name, and the folder they come from.
struct SystemPart
{
    QString kind, path, name, source;
    bool secret = false;
};
std::optional<SystemPart> systemPartNamed(const QString &kind);
// A part's name in the user's language, by its row's path. The saved file
// keeps the English name, so every version reads every file.
QString shownPartName(const QString &partPath);
// Whether a member of the saved file is one this part restores (spec 4.6).
bool isSystemMember(const QString &name, const QString &partPath);
// The root find that lists a part's files, one to a line and relative to its
// source; and of those, the ones restoring would accept. firewalld keeps a
// .old copy beside a zone it writes, and one of those in the file would
// refuse the whole item.
QStringList findSystemFilesArguments(const SystemPart &part);
QStringList saveableSystemFiles(const SystemPart &part, const QStringList &found);
// tar's arguments to write a part to its own archive, its files on standard
// input, NUL-separated.
QStringList createSystemArguments(const SystemPart &part, const QString &archive);
// The file's members under a part, read as the user: every one a folder of
// that part or a regular file with an allowed name, or a problem naming the
// first that is not (INV-4).
struct SystemMembers
{
    QStringList files;
    QString problem;
};
SystemMembers systemMembers(const CheckContext &context, const QString &file, const QString &partPath);

// The rules on a kept drive (GRND-0073 spec 4.3, INV-5), for what gathering
// offers and what a file says alike.
bool isCarriedMount(const CarriedMount &mount);
QList<CarriedMount> carriedMounts(const QByteArray &fstabText);
// The shares to keep: the folders network-shares holds, and other sections
// open to guests, as a path and a flag alone (GRND-0073 spec 4.4, INV-7).
struct FoundShares
{
    QList<CarriedShare> shares;
    QStringList notCarried; // plain words, one per section left behind
};
FoundShares carriedShares(const QByteArray &smbConf, const QString &currentValue);

// For removing secrets (spec 4.8): the members under a secret setting, as
// tar --delete takes them, and the manifest without those settings.
QStringList secretMembers(const QStringList &members, const Manifest &manifest);
Manifest withoutSecrets(const Manifest &manifest);

} // namespace gw
