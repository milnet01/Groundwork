# Groundwork — Design

> **Purpose — so the shape is decided once, and anyone can tell where a
> new piece of work belongs and what it is allowed to touch.**

**This document is a gate.** Work is not broken into items until it is
agreed.

**Status:** agreed (2026-10-02). The user delegated the approval to
Claude, which gave it after the independent review reached its cap.
Amended 2026-10-15 for preparing a drive and carrying a setup over
(GRND-0076 to GRND-0079), and agreed by the user the same day from a
summary. Amended 2026-10-30 for copying GitHub projects and carrying
system settings (GRND-0065, GRND-0073), from the user's answers that day.

What it serves: `docs/discovery.md`, signs S1–S7.

## The shape, in one paragraph

Groundwork is one program with four modes. Started plainly, it opens a
**wizard**: one page per level, then a review page, then a run page. The
wizard never has root. When the user presses Apply, it starts a second
copy of itself in **worker** mode. The worker asks for the password once,
does the root work, and reports progress as marker lines on its output.
The worker also runs on its own in a terminal, so a broken desktop can
still use it; there, with no display, `sudo` asks for the password on
the terminal. A **check** mode prints every item's state in a terminal
and changes nothing. An **askpass** mode is the password box `sudo`
calls, so the app needs no desktop's own password helper.

The wizard's first page offers four jobs: **set up this machine**,
**carry this setup over** to a new install, **prepare a drive**, and
**copy your GitHub projects**. On a live system only preparing a drive is
offered, since nothing there lasts. Each job is its own run of pages, and
all root work goes through the worker.

## The levels

The wizard shows the levels in this order, one page each. An item
starts switched on only in Essentials, and only if its check says it is
not done (S1, S4). An item whose apply accepts a licence for the user
never starts switched on, at any level; the user switches it on, and
its row names the licence. No item depends on one, so switching on
another item never switches it on. An item held off for now starts
switched off too: the spinning-drive scheduler, until the cause of the
desktop freezes is known (user, 2026-12-23). This replaces the kickoff rule that near-universal
extras start on (`docs/brief.md`): what is near-universal is placed in
Essentials. Every item's check runs before any page is shown, so
each row already says "already done", "not done", "not needed here" or
"couldn't tell".

**Bringing the system up to date is a preparation, not a goal.** Every
item that installs packages depends on it, so the installs meet a
current system. An item whose check says it has nothing left to install
does not, so changing its value later brings no update. The preparation
never starts switched on by itself: switching on an
item that installs packages switches it on, and the user may also
switch it on alone. Its row says whether updates are waiting, and S1 does not count it. Keeping a
machine up to date afterwards is OneUp's job.

**Dependencies are kept by both sides.** Switching an item on in the
Wizard switches on what it depends on, and switching one off switches
off what needs it; the rows say why. The Worker, given an item whose
dependency is neither done nor in its list, skips it and says why. **Core owns the rule** for which items start switched
on and for closing dependencies, over the items it is given, so the
Wizard and the Worker apply the same one.

**An item can include another.** Switching it on switches the included
item off, and that row says why; the user may switch it back on. Ants
Terminal includes tree-sitter, which it has built in.

1. **Essentials** — what a desktop user needs for things to work.
   Bring the system up to date; media codecs, including video in the
   browser; Flatpak and Flathub. Hardware support, offered only where
   the hardware is found and lacks it: the NVIDIA driver, video
   acceleration on AMD graphics, sound firmware, Broadcom Wi-Fi.
2. **System setup** — that the system can recover and is protected.
   Btrfs snapshots, the firewall, firmware updates, and laptop power
   settings where there is a battery. RAM protection, which closes the
   most memory-hungry app before the desktop freezes. The emergency
   keyboard escape, which restarts a frozen computer cleanly. A smoother
   scheduler for spinning hard drives, where one is found. A calmer wake
   from hibernation, with missed maintenance jobs spread out. Hibernate
   instead of sleep, for computers that do not wake properly from
   sleep, where the computer can already wake from a swap partition. A 1 GB
   limit on the system log, which deletes the oldest entries first,
   and any older than three months, and leaves 2 GB of the drive free. A
   3-second wait at the boot menu. The freeze recorder, which notes what
   was using memory before a freeze. Less eager swapping, so programs
   stay in memory longer.
3. **Configuration** — choices a new install asks of its owner. The
   computer's name; remote login over SSH; the clock setting, where
   Windows is also installed; NumLock on at the login screen, where
   that screen is SDDM; extra internal drives with a Linux filesystem
   connected at start-up under `/mnt`; folders the user lists, shared on
   the network with no password.
4. **Nice to have** — extras, each its own toggle. Everyday apps,
   gaming with game controllers and GameMode, virtual machines where the
   processor supports them, developer tools, Ants Terminal, the OneUp update app
   beside openSUSE's own updates, a backup tool for the user's
   own files, Microsoft-compatible fonts, and handy command-line
   programs.

Which needs are common comes from the sources in
`docs/research/2026-10-02-sources.md`. Desktop look and feel is not an
item: it differs between desktops, and each desktop's own settings
cover it. A user's own desktop settings can still be carried over from
an old install (§ Carrying a setup over).

After a run, if OneUp is installed, the last page offers to open it.
After a setup run, a button goes back to the choices: it checks the
system again, forgets a saved setup, and opens the first level page
with fresh rows (GRND-0105).

The list of items is one catalogue file in Items, not code spread
across the wizard. Adding an item means adding one item file and one
catalogue line. Each item's commands are taken from current openSUSE
sources when that item is built, and its roadmap item cites them. None
are recorded here.

## Which systems it runs on

It reads `ID` and `VERSION_ID` from `/etc/os-release`, never `NAME` or
`ID_LIKE`.

- `opensuse-tumbleweed` and `opensuse-slowroll` — supported, as the
  rolling family.
- `opensuse-leap` with `VERSION_ID` 16 or later — supported.
- Anything else — not supported, in every mode: the wizard says so in
  plain words and stops; the Worker and check mode print it and exit
  non-zero. That includes Leap 15, Leap Micro, MicroOS
  and other distributions. Leap Micro and MicroOS update through
  `transactional-update`, which every item here would get wrong.

An item that does not exist on a system is "not needed here", not an
error. For example, `fetchmsttfonts` was not found in Leap 16.0's main
repository.

A live system of a supported openSUSE runs the prepare job only. It is
told by `rd.live.image` on the kernel command line. The AppImage starts
on Tumbleweed's XFCE live image and its Rescue CD (0.3.1, measured in
a VM 2026-10-15, GRND-0077). Leap 16 publishes no live image, only
its installer.

## Preparing a drive

The prepare job partitions one drive so that an installer can use it.
It never installs a system, and the openSUSE installer can still do all
of this itself.

- **Choosing the drive.** It lists the drives as `lsblk` reports them,
  without root: name, size, and each partition's size, label and
  filesystem. The drive holding the running system cannot be chosen, nor
  can the stick a live system started from.
- **The layout.** It suggests layouts, and the user may build their own
  instead. The suggestions: the whole drive for openSUSE (start-up
  partition, Btrfs system with snapshots, swap); the same with a
  separate home; and openSUSE in the free space beside Windows. A custom
  layout lists partitions with a size and a use each.
- **Windows.** Where it finds Windows on the drive, it shows a
  checklist before any layout: back up; turn off Fast Startup; check for
  BitLocker; shrink Windows from Windows' own Disk Management. It never
  shrinks Windows itself. Defragmenting is offered as optional advice
  for spinning disks.
- **Confirming.** Nothing is written until the user has seen the drive's
  name, size and contents again, with what will be lost, and switched
  on a switch saying they understand. Then the worker writes the layout
  with root steps.
- **Afterwards.** It reads the drive back and shows the result. It then
  says in plain words what to pick in the installer: which partition is
  which, and which not to format. Agama, Leap 16's installer, can do
  this, but the option is not obvious
  (Source: https://forums.opensuse.org/t/how-to-install-16-0-while-keeping-the-existing-partition-scheme/194202).

Preparing is not an item: it has no "already done", and running it
twice erases twice. Its spec (S5) holds the layouts' sizes and the
exact commands.

## Carrying a setup over

On an installed machine, the carry job gathers five kinds of setup. The
page reads them all without root; pressing Save asks for the password
once, and only when the firewall or printers are switched on:

- **Groundwork's own items** whose check says done.
- **Programs the user asked for**: packages zypper marks as asked for
  (`i+` in `zypper search --installed-only`, readable without root,
  measured 2026-10-15), and Flatpak apps. The list includes some
  packages the installer asked for, such as the kernel; on the new
  install those report "already done".
- **Software sources the user added**: repositories that a fresh
  install and Groundwork's items do not add themselves.
- **Desktop and app settings**: the user's own settings folders, offered
  app by app. Settings that hold secrets (saved passwords, keyrings,
  SSH keys, browser profiles) are marked as such and start switched
  off. Switching one on warns that the saved file will then hold
  secrets; the user decides (ruled by the user, 2026-10-15).
- **System settings**: the firewall, printers, drive mounts and network
  shares (user, 2026-10-30). Printers count as secret. The installer's
  own mounts are never carried, and a restored system file keeps what it
  replaces as a numbered copy. Spec GRND-0073 holds the rules.

The user keeps or drops each part with a switch, and saves the result to
one file wherever they choose; a USB stick is the usual place. It holds
settings and choices, never documents or photos.

On the new install, the setup job's first page offers to start from a
saved file. Each kept Groundwork item starts switched on, except one
that accepts a licence or is held off (§ The levels), which starts off.
Each software source becomes an
item of its own. Programs, Flatpak apps and settings are one item each,
with a switch per entry; everything starts switched on. Sources come
before programs. A program the new system cannot find, or cannot
install beside the rest, is skipped and named at the end. The
installer's own choices, its kernel, boot loader and security
framework, are not carried (user, 2026-10-29; GRND-0086). Settings are copied into the user's home as the user,
never as root, after the programs; a file they would replace is kept
beside it as a numbered copy. Groundwork's other items are offered as
usual (ruled by the user, 2026-10-20; spec GRND-0079). A Flatpak source
other than Flathub is named for the user to add, not added: `flatpak
remote-add` of its address alone fails for want of its key (ruled by
the user, 2026-10-20). A Flathub app saved just for the user comes back
just for them, or for everyone on the computer; the person restoring
chooses per app (ruled by the user, 2026-10-29; GRND-0088).

Where the saved file holds secrets, the last page of that run warns
again, and offers to remove the secrets from the file or to delete the
file. It does either only when the user says so; a user who keeps the
file as it is keeps it (ruled by the user, 2026-10-15).

The saved file's format is a contract between two jobs and two
installs; its spec (S6) holds it.

## Copying GitHub projects

The GitHub job installs `git` and `gh` when they are missing, signs the
user in, lists the repositories the account owns with a switch each, and
copies the chosen ones into a folder, as the user. Forks start switched
off. A folder already at the destination is left alone. The last page of
a set-up run offers this job too (user, 2026-10-30). `gh` holds the sign-in;
Groundwork never reads the token. Spec GRND-0065 holds the detail.

## The parts

Source files are under `src/`; tests and packaging are at the top level.

| Part | Responsible for | Files |
|---|---|---|
| **Core** | Reading the system's identity; the item interface; running a read-only command with a time limit; reading a system file; running the checks it is given; the default selection and dependency closure; the marker format | `core/` |
| **Items** | One file per item: its check, a plain sentence saying what its apply would do, whether that apply accepts a licence, and the steps its apply would run; the catalogue listing every item | `items/` |
| **Worker** | Getting root once and keeping it; running steps in order; stopping only between items; the log | `worker/` |
| **Wizard** | The pages, the rows, reading markers from the worker, the askpass box | `gui/` |
| **Drives** | Reading the drives; the suggested layouts; the steps that write a layout | `drives/` |
| **Carry** | Gathering a setup; reading and writing the saved file; turning a saved file into a selection | `carry/` |
| **GitHub** | Reading the list of repositories; the steps that copy them | `github/` |
| **Entry** | Choosing the mode: from the command line, or, for askpass, from an environment variable the Worker sets, because `SUDO_ASKPASS` names a program path and carries no option (`man sudo`, `-A`); check mode, which prints Core's results for the catalogue's checks | `main.cpp` |
| **Tests** | Unit tests and the fake-command scenarios | `tests/` |
| **Packaging** | The AppImage build; the RPM spec, and the scripts that build it on OBS | `packaging/appimage/`, `packaging/opensuse/`, `packaging/obs/` |

The marker format is OneUp's: `@@NAME@@|field|field`, one per line, on
standard output.

**The Worker's interface** is one reference file, created by the
Worker's roadmap item: its markers, its command line, and where the
stop file lives. The Worker takes the ids of the items to run on its
command line, with the language to speak. Given no items, it runs the
items the Wizard would start switched on; given no language, it uses
the system's. It runs items in catalogue order, whatever order the ids
arrive in, and the catalogue lists every item after what it depends on.
The Wizard never starts it with an empty selection: Apply is
unavailable until an item is switched on. The Worker translates the
text it produces itself. Given a saved setup file as well, it builds
that file's items with Carry, and their ids can be named like any
other. The prepare job starts it with a layout to write instead of
items.

## What may depend on what

- **Core depends on Qt Core only.** It never includes anything from
  Items, Worker or Wizard.
- **Items depend on Core only.** An item never runs a command or opens
  a file itself. Its check names the read-only commands and system
  files it needs, and how to read them; Core runs and reads them. Its
  apply returns a list of steps, which the Worker runs.
- **Drives, Carry and GitHub depend on Core and Items only**, as Items do
  on Core: they name commands and return steps, and run nothing
  themselves.
- **Worker and Wizard depend on Core, Items, Drives, Carry and GitHub,
  never on each other.**
  They meet only through a child process: the Wizard starts the Worker,
  reads its markers, and asks it to stop by writing a file. No shared
  memory, no signals.
- **Only the Worker's privilege file calls `sudo`.** Every root step goes
  through it. Nothing else may start a root process.
- **No shell.** Every command is a fixed argument list. Nothing builds a
  command string for `sh -c`.
  One exception, accepted by the user on 2026-12-23: extra drives hand an
  empty drive to the user through a fixed `sh -c` script, which takes no
  user text, only the mount point and owner as arguments
  (`src/items/extradrivesitem.cpp`).
  A step may carry text for its command's standard input; a file is
  written that way, by `dd of=<path> status=none`, so its text stays
  out of the log.
- **Entry may depend on every part**; no part depends on Entry.
- **The Wizard refuses to start as root.**
- **The Wizard starts one command that changes anything itself:** `gh
  auth login`, as the user, because a sign-in must be cancellable while
  it waits and the Worker stops only between items.

## What every part does the same way

- **Check results** are one of: done, not done, not needed here,
  couldn't tell. "Couldn't tell" carries a reason and is never shown as
  done. A skipped repository is "couldn't tell", not "up to date" —
  except in the update item's check, which reports the updates the
  other repositories offer and names the one it skipped, so one
  unreachable repository does not block every install.
- **Step results** are ok, skipped or failed, with a detail line. An
  item whose dependency failed, or was skipped for any reason but
  "already done" or "not needed here", is skipped too, saying why; all others still run.
  A dependency left out of the run blocks the same way unless its
  check reads "already done" or "not needed here".
  Each item states what it depends on. A refused password skips each
  item that needs root, and its dependants, and the rest still run;
  the run's end names those skipped, and a later run retries them,
  since their checks still read "not done".
- **The Worker re-checks before it applies.** It runs an item's check
  immediately before the item's steps, and applies on "not done", or
  on "done" when the value chosen differs from the one in place, such
  as a changed list of shared folders (GRND-0066 spec 4.7).
  Any other result skips the item: "skipped, already done", "skipped,
  not needed here", or skipped with the reason it couldn't tell.
- **zypper's exit codes in an apply step** are read with OneUp's rule:
  0, 100–103 and 106 are success. 106 also means a repository was
  skipped, and the user is told which. 103 means zypper updated itself,
  so the step is run once more to finish (`man zypper`, EXIT CODES).
  One step departs from it: when installing the carried programs exits
  4 or 8, the Worker installs them in parts. That step ends ok with the
  names that failed alone left out, within the limits in spec
  GRND-0079 § 4.4. In
  a check, 106 gives "couldn't tell", except in the update item's
  check (Check results, above).
- **Stopping** is cooperative, between items. The Worker never signals a
  running zypper. Closing the window during a run asks the Worker to
  stop and hides the window; the Wizard's process stays until the
  Worker has finished the current item and exited, so neither Qt nor
  the AppImage's mount ends the Worker early. Where the stop file
  cannot be written, the window stays and says the run goes on to its
  end. The Worker also survives its output being closed.
- **One window at a time.** A second window says one is open and
  closes, since two would share the choices and stop files
  (`anotherCopyHolds`). Groundwork takes away other users' access to
  the state folder, `$XDG_STATE_HOME/groundwork` (`makeStateDir`),
  since it holds the user's choices and logs.
- **Root** is asked for once per run. Every `sudo` is started directly
  by the Worker process, never by a helper or a shell: with no
  terminal, `sudo` keys its remembered password to the process that
  started it (`man sudoers`, `timestamp_type`, default `tty`, which
  falls back to the parent process). So the Worker keeps the password
  fresh by running `sudo -n -v` on its own timer. Reading a root
  command's output through a pipe is fine. The password box says in
  plain words whose password `sudo` wants. That is root's on Tumbleweed
  (`Defaults targetpw` in `/usr/etc/sudoers`, read 2026-10-02), and the
  user's own on Leap 16 (GRND-0013). The Worker passes `sudo -p %p`,
  so the box receives only that name. With a display, `sudo -A` shows the app's own password
  box; without one, `sudo` asks on the terminal. Started from the
  window, the run page asks in a field of its own (GRND-0102,
  GRND-0108). Askpass mode is a process of its own, so a click on the
  window could hide its box. So the run page listens on a socket in a
  folder only the user can open (`PasswordChannel`), askpass mode asks
  it for the password, and the page shows the box's form in place.
  With no window listening, askpass mode shows its own box.
- **Logging** goes to one file per run under the user's state directory,
  and the Worker's output is mirrored there.
- **Persistence:** none, beyond the logs, the window's own settings
  (its colour theme, in `groundwork/settings.conf` under the user's
  config folder), and
  a saved setup file written where the user chooses. Every run starts
  from fresh checks, a run started from a saved file included.
- **Text** is plain words, written for someone new to openSUSE, and
  every string a user sees is translatable at its source, items'
  titles, sentences and details included. The language follows the
  system's, and the first page offers a choice. A translation no native
  speaker has checked yet ships marked as a draft: the first page's
  choice says so, and so does that page when the draft is the language
  in use. English and checked translations carry no mark. A language
  whose script no installed font covers is named in English in the
  choice and cannot be chosen, and Groundwork starts in English rather
  than in it. A right-to-left language mirrors the layout. Commands a check reads still run with
  `LC_ALL=C`, whatever the user's language. The window follows the
  system's font size and colour scheme, and works at large font sizes.
  Where the desktop is dark but Qt's own colours are light, it opens
  in its Dark theme. The first page offers other
  themes, high contrast among them, and remembers the choice.
- **Tests never touch the real system.** Items name every command
  bare (`zypper`, never `/usr/bin/zypper`), so fakes placed first on
  `PATH` replace them. Core's file reader and every state path take a
  root directory that tests redirect.

## Where each sign is delivered

| Sign | Delivered by |
|---|---|
| S1 — a set-up machine changes nothing | Items' checks, run by Core; the Worker's re-check before apply |
| S2 — one button and one password on a fresh system, video plays | The whole: the Essentials items, the Worker, the Wizard, the AppImage |
| S3 — each row says what it would do, in the user's language | Each item's translatable sentence; the translations; the Wizard's rows |
| S4 — levels in order, any item switched on or off, only those run | The Wizard's pages and toggles; the Worker runs only the items it is given |
| S5 — a drive changes only after the user confirms it | Drives; the Wizard's prepare pages; the Worker |
| S6 — a setup carried over starts the new install | Carry; the Wizard's carry pages and its first page |
| S7 — chosen GitHub projects copied into a chosen folder | GitHub; the Wizard's GitHub pages; the Worker |

## The stack, and what it rules out

- **C++20 and Qt 6 (Core and Widgets), built with CMake, tested with Qt
  Test under CTest, translated with Qt's Linguist tools** — the user's
  choice, and Qt has a wizard component
  (ADR-0001). Runner-up: Python and PySide6, copying OneUp.
- **One AppImage** carries the program and its Qt libraries (ADR-0002).
  It is built on the oldest supported system, so its libraries are not
  newer than any supported system's.
- **Rules out:**
  - a polkit policy or any file installed system-wide, since an AppImage
    installs none;
  - YaST, which Leap 16.0 removed;
  - Python, and any library that is neither bundled in the AppImage nor
    part of a base install;
  - a window running as root;
  - systems that update through `transactional-update`.

## Close calls

- [ADR-0001](decisions/ADR-0001-cpp-and-qt.md) — C++ and Qt, not Python.
- [ADR-0002](decisions/ADR-0002-appimage-in-0-1-0.md) — the AppImage
  ships in 0.1.0.
- [ADR-0003](decisions/ADR-0003-packman-essentials.md) — codecs come
  from Packman's Essentials repository, not the full one. Superseded by
  ADR-0004.
- [ADR-0004](decisions/ADR-0004-packman-full.md) — the full Packman
  repository, with the system switched to its builds.

## Cold-eyes loop log

| Loop | Date | Lanes | Q1 | Q2 | Q3 | Q4 | Outcome |
|------|------|-------|----|----|----|----|---------|
| 1 | 2026-10-02 | 2, each holding every question | 2 | 4 | 5 | — | 11 verified, 11 fixed; 3 dismissed as not changing the design (the keep-alive mechanism, which password `sudo` asks for, Slowroll's Packman tree: each settled by its item). Before dispatch, building the packet found the research record's rootless firewall check false; fixed in 3aa443f, outside the subject. Discovery's S1, S2 and supported systems narrowed to match, per `workflow.md` § 4. |
| 2 | 2026-10-02 | 2, each holding every question | 1 | 4 | 4 | — | 9 verified, 9 fixed: the catalogue moved from Core to Items; the update item starts on only with another item, keeping S1; the Worker's command line, default and stop file have one owner; dependencies are kept by Wizard and Worker; zypper's rule is scoped to apply steps, 103 re-runs (`man zypper`); `ID_LIKE` never read; askpass mode is chosen by an environment variable (`man sudo`); one collision this loop's own fix created (the Worker's default) fixed before commit. 3 dismissed as settled by an item: the keep-alive mechanism, FUSE on a fresh install (ADR-0002 already requires it), the NVIDIA key prompt at boot. |
| 3 | 2026-10-02 | 2, each holding every question | 0 | 3 | 5 | — | 8 verified, 8 fixed: the update item is a dependency of every installing item and S1 does not count it (discovery's S1 narrowed to match); a failed item skips only its dependants; the Wizard never sends an empty selection; Core owns the default selection and dependency closure; the Worker applies only on "not done"; the keep-alive follows OneUp's engine; the password box shows `sudo`'s prompt (root's password, measured); the library rule allows what the AppImage bundles. Askpass by environment variable measured: `sudo -A` passes the caller's variable and the prompt as the first argument. At the ADR cap: this loop's fixes are read by no lane. Calm cap: of the 8, 5 landed on text loops 1–2 wrote (update rule, dependencies, Worker default, keep-alive, default selection), all unpropagated consequences of loop 2's update decision rather than repairs of repairs. Second share: the whole document was new in this gate, so every finding is inside the armed span by construction. |
| 4 | 2026-10-02 | 2, each holding every question | 0 | 2 | 5 | — | New run, armed by the translation amendment (7a963e1). 7 verified, 7 fixed: the Worker takes the language on its command line and translates its own text (in the change); and, outside it, every mode refuses an unsupported system; a dependency skipped for any reason but "already done" skips its dependants; switching a dependency off switches off what needs it; the Worker runs items in catalogue order; every `sudo`, keep-alive included, is started by the Worker itself (`man sudoers`: `timestamp_type` default `tty`, falling back to the parent process; read 2026-10-02), and a pipe from the Worker's own child is allowed. The out-of-change findings were fixed here rather than filed, because the next item built under the design needs them and filing would start another run on the same text. Dismissed: FUSE on a fresh install, already ADR-0002's requirement. |
| 5 | 2026-10-02 | 2, each holding every question | 0 | 2 | 3 | — | 5 verified, 5 fixed: the update item can be switched on alone, keeping S4 (both lanes); items name commands bare so fakes on `PATH` replace them (both lanes); the update check reports a skipped repository without blocking every install; source paths are under `src/`, tests and packaging at the top level; the Wizard's process stays until the Worker exits, so neither Qt nor the AppImage mount ends it early. The last three were settled from the lanes' open questions. Unrunnable here: the AppImage mount behaviour, for GRND-0012 to confirm. |
| 6 | 2026-10-02 | 2, each holding every question | 0 | 1 | 1 | — | 2 verified, 2 fixed: the zypper rule's 106-in-a-check now names the update check's exception (both lanes; loop 5's own fix had not been carried into it); a dependency "not needed here" no longer skips its dependants (from a lane's open question). This run's cap (loops 4–6): these fixes are read by no lane; implementation is their reader. Own-fix share of the final loop: 1 of 2, an unpropagated consequence of loop 5's exception rather than a repair of a repair, so a calm cap. Second share: the run was armed by 7a963e1's translation amendment, and 1 of the run's 14 findings lay inside it. Open, for GRND-0007: whether Leap 16 also asks for root's password (`targetpw` read on Tumbleweed only). |
