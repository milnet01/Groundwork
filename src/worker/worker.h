// The Worker (docs/design.md; its interface is
// docs/reference/worker-interface.md): runs the given items in catalogue
// order, re-checking each before applying it, and reports progress as
// marker lines on standard output and in a log file.
#pragma once

#include "core/filereader.h"
#include "core/item.h"
#include "core/selection.h"
#include "core/systemidentity.h"
#include "privilege.h"

#include <QFile>
#include <QHash>
#include <QStringList>

#include <optional>

namespace gw {

class Worker
{
public:
    enum Exit { Ok = 0, Failed = 1, Usage = 2, Unsupported = 3, AuthFailed = 4, Stopped = 5 };

    Worker(const Catalogue &catalogue, FileReader files, QString stateDir);

    // values: what the user gave items that take one, keyed by item id.
    int run(const QStringList &ids, const QHash<QString, QString> &values = {});

    // Writes the layout in the file to the drive it names, as one item,
    // prepare-drive (GRND-0076). It trusts nothing in the file.
    int prepareDrive(const QString &layoutPath);

    // Saves the settings and choices in the choices file to one file, as
    // one item, save-setup (GRND-0078). It asks for root only when the
    // firewall or printers are kept (GRND-0073 INV-2). It trusts nothing in
    // the choices file.
    int saveSetup(const QString &choicesPath);

    // Runs ids as run() does, with the items a saved file's kept parts
    // become (GRND-0079). Every entry in the choices file must be in the
    // saved file it names, read again here; otherwise nothing runs.
    int runFromSetup(const QString &choicesPath, const QStringList &ids, const QHash<QString, QString> &values = {});

    // Removes the secret settings from a saved file, as one item,
    // remove-secrets, with no root step (GRND-0079 spec 4.8).
    int removeSecrets(const QString &file);
    // Deletes a saved file, as one item, delete-setup-file, as the user.
    int deleteSetupFile(const QString &file);

    // Installs git and gh, as one item, github-tools (GRND-0065 spec 4.7).
    int installGithubTools();
    // Copies the projects in the choices file, one item each, as the user
    // (GRND-0065 spec 4.5). It trusts nothing in the file: a bad folder or
    // name refuses the run before any step.
    int copyGithub(const QString &choicesPath);

private:
    enum class Outcome { Ok, SkippedDone, SkippedNotNeeded, SkippedOther, Failed };

    void openLog();
    void say(const QString &line);
    bool stopRequested() const;
    // Asks for the password the first time a root step is about to run.
    bool ensureRoot();
    // Runs one step; returns false on failure, with a detail line.
    // lines, when given, collects the output; echo off keeps it out of the
    // run's output and log, as a long listing would fill them.
    bool runStep(const QString &itemId, const Step &step, QString *detail, QStringList *lines = nullptr,
                 bool echo = true);
    // Runs a Zypper step again over each half of names, splitting a half
    // that clashes, until a name clashes alone. Returns false, with code,
    // on another failure or once lonesLeft names have clashed alone. Sets
    // installed when any part installs; a part that skipped a source says
    // so, once a step.
    struct Parts
    {
        QString itemId;
        int lonesLeft;
        bool installed = false;
        bool sourceSkipped = false;
    };
    bool installInParts(const Step &step, const QStringList &names, int *code, Parts *parts);
    // A HINT that a software source was skipped, once per step (exit 106).
    void sayIfSourceSkipped(const QString &itemId, int code, const QStringList &output, bool *said);
    int runZypper(const QStringList &argv, const QByteArray &input, QStringList *lines = nullptr, bool echo = true);
    // A sentence naming a nearly full disk a step may have written to, or
    // empty when each has room (GRND-0087).
    QString fullDisk();
    // One item's STEP_BEGIN, then endOne(id, ok, detail) says its STEP_END
    // and DONE.
    void beginOne(const QString &id, const QString &title);
    int endOne(const QString &id, bool ok, const QString &detail);
    // Says DONE with these counts, and returns the run's exit code.
    int sayDone(int ok, int failed, bool stopped);
    // This system, or nothing after saying UNSUPPORTED.
    std::optional<SystemIdentity> supportedSystem();
    // Says AUTH failed once the password was refused, and returns AuthFailed.
    int authFailed();
    int runCommand(const QStringList &argv, const QByteArray &input = {}, QStringList *lines = nullptr,
                   bool echo = true);

    // A run from a saved file points this at the catalogue with its items.
    const Catalogue *m_catalogue;
    FileReader m_files;
    QString m_stateDir;
    QFile m_log;
    Privilege m_privilege;
    // Where a save or a copy puts the user's files, such as a USB stick;
    // fullDisk asks about it too (GRND-0173).
    QStringList m_filesGoTo;
    enum class Auth { NotAsked, Ok, Failed } m_auth = Auth::NotAsked;
};

} // namespace gw
