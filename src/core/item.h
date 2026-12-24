// The interface every setup item implements (docs/design.md, The parts).
// An item never runs a command or opens a file itself: its check asks the
// CheckContext, which Core implements, and its apply returns steps that the
// Worker runs.
#pragma once

#include "commandrunner.h"
#include "filereader.h"
#include "systemidentity.h"

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

#include <optional>

namespace gw {

// The design's four levels, in the order the wizard shows them.
enum class Level { Essentials, SystemSetup, Configuration, NiceToHave };

enum class CheckState {
    Done,         // "already done"
    NotDone,      // "not done"
    NotNeeded,    // "not needed here": absent hardware, unavailable package
    CouldNotTell, // "couldn't tell": never shown as done; detail says why
};

struct CheckResult
{
    CheckState state = CheckState::CouldNotTell;
    QString detail; // plain English; required for CouldNotTell
    QString currentValue = {}; // what is applied now, for an item that can read it
    // A folder-list item: folders something else already has, with the name
    // to give for each.
    QMap<QString, QString> heldFolders = {};
    // An item that installs packages: its apply would install none now, so it
    // needs no preparation (GRND-0111).
    bool nothingToInstall = false;
};

// In a step's argv, replaced by the value the user gave the item.
inline const QString kValuePlaceholder = QStringLiteral("{value}");

// One command the Worker runs for an apply.
struct Step
{
    enum class Tool { Generic, Zypper }; // Zypper: read with zypper's exit-code rule
    QStringList argv;
    bool needsRoot = false;
    Tool tool = Tool::Generic;
    QString label; // plain English, shown on the run page
    // Exit codes besides 0 that mean success for a Generic step, such as
    // fwupdmgr's 2, "nothing to do" (measured 2026-10-02).
    QList<int> alsoOk = {};
    // Fed to the command's standard input; how a step writes a file.
    QByteArray input = {};
    // A Zypper step's first package name in argv, or 0. When those names
    // clash with the system, the Worker installs them in parts, so one
    // name does not stop the rest (GRND-0086). The step can then end ok
    // with names left out; only a carried item's check is run again after,
    // to name them, so set this on a carried item's step alone.
    qsizetype namesFrom = 0;
};

// A root step that makes each directory, with its parents.
inline Step makeDirectoriesStep(const QStringList &dirs, const QString &label)
{
    return {QStringList{QStringLiteral("mkdir"), QStringLiteral("-p")} + dirs, true, Step::Tool::Generic, label};
}

// A root step that writes text to path, replacing it. dd prints nothing with
// status=none, so the file's text stays out of the run's log.
inline Step writeFileStep(const QString &path, const QByteArray &text, const QString &label)
{
    return {{QStringLiteral("dd"), QStringLiteral("of=") + path, QStringLiteral("status=none")},
            true, Step::Tool::Generic, label, {}, text};
}

// A root step that adds text to the end of path, leaving what is there.
inline Step appendFileStep(const QString &path, const QByteArray &text, const QString &label)
{
    return {{QStringLiteral("dd"), QStringLiteral("of=") + path, QStringLiteral("oflag=append"),
             QStringLiteral("conv=notrunc"), QStringLiteral("status=none")},
            true, Step::Tool::Generic, label, {}, text};
}

// What a check may ask of Core.
class CheckContext
{
public:
    explicit CheckContext(FileReader files, CommandRunner commands = {})
        : m_files(std::move(files)), m_commands(commands) {}

    std::optional<QByteArray> readFile(const QString &path) const { return m_files.read(path); }
    bool fileExists(const QString &path) const { return m_files.exists(path); }
    // Hidden entries, such as a home folder's dot-files, only when asked.
    QStringList entries(const QString &dir, bool hidden = false) const { return m_files.entries(dir, hidden); }
    bool canList(const QString &dir) const { return m_files.canList(dir); }
    QString linkTargetName(const QString &path) const { return m_files.linkTargetName(path); }
    CommandResult run(const QStringList &argv, int timeoutMs = CommandRunner::DefaultTimeoutMs,
                      qint64 maxOutBytes = -1) const
    {
        return m_commands.run(argv, timeoutMs, maxOutBytes);
    }

private:
    FileReader m_files;
    CommandRunner m_commands;
};

// Whether rpm knows the package; nothing when rpm could not be asked.
inline std::optional<bool> packageInstalled(const CheckContext &context, const QString &name)
{
    const CommandResult r = context.run({QStringLiteral("rpm"), QStringLiteral("-q"), name});
    if (!r.started || r.timedOut)
        return std::nullopt;
    return r.exitCode == 0;
}

class Item
{
public:
    virtual ~Item() = default;

    virtual QString id() const = 0;      // stable, used on the Worker's command line
    virtual Level level() const = 0;
    virtual QString title() const = 0;   // the row's name
    virtual QString applySentence() const = 0; // S3: what applying would do
    virtual QStringList dependsOn() const { return {}; }
    virtual bool installsPackages() const { return false; }
    // A preparation never starts switched on by itself; an item that installs
    // packages depends on it, unless its check says it has nothing to install
    // (docs/design.md, The levels).
    virtual bool isPreparation() const { return false; }
    // True when the apply accepts a licence for the user. Such an item never
    // starts switched on, and no item may depend on one (docs/design.md, The
    // levels).
    virtual bool acceptsLicence() const { return false; }
    // True for an item held off for now: offered, but it starts switched on
    // neither by itself nor from a saved file (docs/design.md, The levels).
    virtual bool startsSwitchedOff() const { return false; }
    // Items this one includes, so switching it on switches them off; the
    // user may switch them back on (docs/design.md, The levels).
    virtual QStringList includes() const { return {}; }
    // Items that offer this one themselves, such as a program that installs
    // it on first start; while one is switched on, this row says so.
    virtual QStringList alsoOfferedBy() const { return {}; }
    // Non-empty for an item that takes a value from the user, such as the
    // computer's name: the field's label. Its steps carry kValuePlaceholder.
    virtual QString valuePrompt() const { return {}; }
    virtual bool isValidValue(const QString &) const { return true; }
    // True for an item whose value is a list of folders rather than a line of text.
    virtual bool valueIsFolderList() const { return false; }
    // Why a folder cannot go on such a list, in a sentence; empty if it can.
    virtual QString whyRefused(const QString &) const { return {}; }

    virtual CheckResult check(const CheckContext &context) const = 0;
    // The steps can differ by system (dup on the rolling family, update on
    // Leap) and by what is already configured, which the context reads
    // without root.
    virtual QList<Step> applySteps(const SystemIdentity &system,
                                   const CheckContext &context) const = 0;
    // The steps for the value given. What the Worker calls; an item that
    // writes a file built from its value overrides it.
    virtual QList<Step> applyStepsFor(const SystemIdentity &system, const CheckContext &context,
                                      const QString &) const
    {
        return applySteps(system, context);
    }
};

} // namespace gw
