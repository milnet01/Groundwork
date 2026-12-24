# Changelog

All notable changes to Groundwork are documented in this file.

The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this
project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

The `[Unreleased]` block stays at the top, always, even when empty.

## [Unreleased]

## [0.7.0] - 2026-12-24

**Theme:** Fixes from the 2026-12-22 review

### Added

- While Groundwork works, a progress bar shows how far along it is, and
  a large, bold line names the step it is on now. (GRND-0122)

### Changed

- When the password is not accepted, Groundwork no longer stops. It
  skips only what needs the password, does everything else, and at the
  end lists what it skipped. Running Groundwork again tries those
  again. (GRND-0157)
- Groundwork starts sooner, the save page and your GitHub project list
  appear faster, and large saved files are handled much quicker.
  (GRND-0197, GRND-0199, GRND-0200, GRND-0203, GRND-0204, GRND-0208,
  GRND-0209)

### Fixed

- The help text in the terminal now says that running Groundwork on its
  own opens the window. (part of GRND-0224)
- Setting up extra drives no longer treats a folder under /mnt that it
  cannot look into as empty. The drive gets a folder of its own name, so
  nothing already there is hidden. (part of GRND-0221)
- "Smoother spinning hard drives" no longer fails when it is applied
  on a recent system. It also now stays switched off until you switch
  it on, even when your saved file says you had it before, while the
  cause of some desktop freezes is still unknown. (GRND-0119)
- A shortcut (link) among your saved settings that came back as an
  empty file, because the restore was cut off part-way, is now seen as
  not restored. Running Groundwork again puts the link back.
  (GRND-0121)
- Sharing folders on the network no longer fails when part of a shared
  folder's path is missing, such as a drive not yet plugged in. Samba
  is still turned on, and the row names the folder it cannot find.
  (GRND-0118)
- The app no longer closes by itself when you go back and change a
  choice, or press a saved-file button during a re-check. Closing the
  window at the password question no longer leaves it running unseen.
  (GRND-0145, GRND-0147, GRND-0148)
- The delete question now always deletes the file it names, and other
  buttons wait while passwords or the file are being removed.
  (GRND-0146, GRND-0163)
- A background re-check no longer undoes your choices or throws you out
  of the GitHub pages. (GRND-0162, GRND-0164)
- Long pages scroll, and with large text the window stays within the
  screen. (GRND-0149, GRND-0150, GRND-0165, GRND-0166)
- A slow drive no longer freezes the window. (GRND-0205, GRND-0206,
  GRND-0207)
- Saved shares follow their switches: one you switch off, go back on, or
  drop with the saved file is no longer shared. (GRND-0126)
- Restored drives come back where they were, so shares on them work, and
  swapped or repeated drive entries are handled properly. (GRND-0144,
  GRND-0155, GRND-0156, GRND-0168)
- One drive that will not connect no longer leaves the others behind,
  and an empty new drive open on the desktop is still handed to you.
  (GRND-0169, GRND-0170)
- Restoring no longer stops or loses settings because one settings
  folder is a shortcut, because new files are private by default, or
  because the print service restarts part-way. (GRND-0154, GRND-0158,
  GRND-0159)
- Copying GitHub projects no longer hangs waiting for an unseen
  password, and an old, dead GitHub sign-in no longer blocks the job.
  (GRND-0160, GRND-0161)
- Settings you wrote by hand for services and software sources are now
  read correctly. (GRND-0167, GRND-0171)
- A full USB stick or projects folder is now reported as full.
  (GRND-0173)
- A newly added app can no longer have its saved passwords treated as
  safe to copy by mistake. (GRND-0196)
- Many smaller faults are fixed in saving and restoring, extra drives,
  shared folders, the screens, the choice of language and the GitHub
  job. (GRND-0213, GRND-0216, GRND-0217, part of GRND-0215, part of
  GRND-0219, part of GRND-0221)
- The words "Firewall" and "Printers", shown while your setup is saved
  or restored, now appear in your language. The new translations are
  drafts. (GRND-0213)
- When a software source cannot be read and is skipped, Groundwork now
  says which one. (part of GRND-0215)
- When a saved file holds more shared folders than the list can take,
  Groundwork now names the ones it did not add. When your GitHub project
  list cannot be read, the message no longer tells you to go back on a
  page that may have no Back button. (part of GRND-0219)
- Translations were corrected after a machine check. All translations
  are still drafts. (part of GRND-0033, part of GRND-0035, part of
  GRND-0036, part of GRND-0040)

### Security

- A doctored saved setup file can no longer take over the computer or
  fill its disk. Restoring extra drives accepts only local drives, the
  firewall and printer restore never reads the file as administrator
  and sets safe permissions itself, and malformed names are refused.
  (GRND-0124, GRND-0129, GRND-0130, GRND-0139, GRND-0140)
- Restoring shared folders no longer opens them wider than they were.
  Look-only folders stay look-only, and shares that were switched off or
  limited to certain people or computers are not brought back; the
  summary names them. (GRND-0132, GRND-0133)
- Folders are checked where they really are, not where a shortcut says.
  Private keys cannot be shared by another path, copied projects cannot
  land among hidden settings, and your own shares are not taken over
  when the sharing settings file cannot be read. (GRND-0134, GRND-0135,
  GRND-0136, GRND-0143)
- Your saved setup file can no longer be read by other accounts on the
  computer, and saving printer or firewall settings can no longer be
  used to overwrite system files. (GRND-0128, GRND-0138)
- Backup copies of the Claude Code sign-in file now start switched off
  and warn, like the file itself. (GRND-0131)
- The password box shows its question as plain text, and the typed
  password is wiped from memory after use. (GRND-0141, GRND-0142)

## [0.6.1] - 2026-11-06

**Theme:** Your own set-up.

### Added

- A new switch beside "Tools for Claude Code": "openSUSE Build Service
  tool" installs `osc`, for building and publishing packages on OBS.
  It starts off, like every other program. (GRND-0113)
- A new System setup switch, "Hibernate instead of sleep", for computers
  that do not wake properly from sleep. It turns sleep off and keeps
  hibernate, with one settings file in `/etc/systemd/sleep.conf.d/`;
  deleting that file undoes it. It starts off. It is offered only where
  Secure Boot is off and the computer already wakes from a swap
  partition at least as large as its memory. It never changes start-up
  settings. (GRND-0068)

## [0.6.0] - 2026-11-06

**Theme:** Your own set-up.

### Added

- A new job on the first page, also offered at the end of a set-up run:
  copy your GitHub projects to this computer. It installs `git` and `gh`
  if they are missing, signs you in with a code in your browser, lists
  your own projects with a switch each (forks start off), and copies the
  ones you keep into a folder you choose. A folder already there is left
  as it is. (GRND-0065)
- A saved setup can carry system-wide settings: firewall rules, printers,
  extra drives and shared folders. Saving asks for your password once,
  only when the firewall or printers are switched on. Printers start off
  and warn, since a printer's address can hold a password. On the new
  install each kept kind has a switch, and a file it replaces is kept
  beside it as a numbered copy. (GRND-0073)

### Fixed

- Saving a setup with no app settings switched on never finished. It now
  saves. (Found while building GRND-0073.)
- A folder shared from a newly formatted drive was listed on the network
  but would not open where SELinux is on. Groundwork now gives the
  folders above it their proper SELinux type, and on a saved setup it
  connects kept drives before sharing. (GRND-0114)

### Security

- A saved setup now treats the sign-in folders of Claude Code, OBS
  (`osc`), npm, PyPI and Cargo as secrets: they start switched off and
  warn, as SSH keys already do. (GRND-0112)

## [0.5.2] - 2026-10-30

**Theme:** Ready for the next install.

### Added

- **Groundwork remembers your colour theme.** The theme you pick on
  the first page is the one the window opens in next time.
- **A "Back to my choices" button after a run.** It checks the computer
  again and returns to the lists of items, so you can pick more without
  restarting Groundwork.
- **Extra drives connect at start-up** (GRND-0067). Your other
  internal drives appear in `/mnt`, named after their labels, every
  time the computer starts. A missing drive never stops it starting.
  An empty drive becomes yours to save to. USB and Windows drives
  are left out.
- **Share folders on the network** (GRND-0066). List the folders you
  want other computers at home to open, and choose for each whether
  people may only look or may also add, change and delete files. Anyone
  on the network can get in with no password, and the row says so.
  System folders and your home folder as a whole are refused. Shares
  you already have stay as they are.

### Changed

- **Changing your shared folders no longer runs a system update**
  (GRND-0111). Once the sharing programs are installed, Groundwork
  leaves the update off, and the folder list changes straight away.
- **The window opens wider, with its items in two columns.** You scroll
  less. A narrower window, or a large font, goes back to one column.
- **A step that fails on a nearly full disk now says so.** Its
  message names the full disk and how much space is left, where it
  showed only an exit code.

### Fixed

- **The password box can no longer hide behind the main window.** The
  "Setting up" page now asks for the password in a field of its own,
  so nothing pops up.
- **The window opens wide.** It opened narrow, so its rows wrapped
  until the window took the screen's whole height.
- **The window keeps one size from step to step.** It changed size at
  every step, and could be seen to close and reopen. It now opens at
  one size, and a longer page scrolls.
- **RAM protection counts earlyoom.** A computer already guarded by the
  earlyoom memory watchdog read "not done", and applying would have
  added a second watchdog.
- **Calmer wake ignores switched-off jobs.** A maintenance job that
  never runs kept the item "not done".

## [0.5.1] - 2026-10-29

**Theme:** Ready for the next install.

### Fixed

- **Groundwork builds again with Qt versions older than 6.5.**
  0.5.0 was tagged but never published, since its check on GitHub
  failed for this; 0.5.1 carries all of 0.5.0's changes.

## [0.5.0] - 2026-10-29

**Theme:** Ready for the next install.

### Added

- **Carrying a setup over: Groundwork lists what is set up on this
  computer, lets you keep or drop each part, and saves it to one file,
  a USB stick being the usual place.** The file holds Groundwork's items
  that are done, the programs you asked for, the software sources you
  added, and your settings app by app. Settings that hold saved
  passwords or keys start switched off, and switching one on says the
  file will then hold them. A file Groundwork cannot read, such as one
  owned by root, is left out, and the save names its setting. A
  software source whose signing key is not fetched over https cannot
  be carried, and its row says why.
  (GRND-0078, GRND-0085)
- **Starting a new install from a saved setup: on the first page, switch
  on "Start from a saved setup" and choose the file.** What you kept
  starts switched on: Groundwork's items, your software sources, your
  programs, Flatpak apps and settings, each list with a switch per
  entry. One run puts them back, settings last and as you. A program
  this system cannot find or cannot install is skipped and named at the
  end, without stopping the others. The kernel, boot loader and
  security framework are left to the new install's own choice. A
  settings file that would be replaced is kept as a numbered copy. A
  software source that does not check signatures, or comes from another
  system, starts switched off, saying why. Flatpak sources other than
  Flathub are named for you to add. A Flathub app you had just for
  yourself comes back just for you, with no password, or for everyone
  on this computer if you switch that on. Where the file holds saved
  passwords or keys, the last page offers to remove them from it or
  delete it. (GRND-0079, GRND-0086, GRND-0088)
- **Claude Code, Anthropic's coding assistant, among the developer
  tools.** It installs from Anthropic's signed repository, so system
  updates keep it up to date. Using it needs a paid Claude plan. It
  shows as done when `claude` is already installed. (GRND-0082)

### Fixed

- **Preparing a drive with 4096-byte sectors now finds its free space
  and checks the new partitions correctly.** Each partition's start was
  read eight times too far along the drive. (GRND-0076)
- **Changing the language while Groundwork is still checking or
  gathering no longer risks a crash.**
- **When the Worker cannot start, the run page now ends and says so,
  instead of waiting forever.** A second run on the same page, such as
  removing saved passwords, reports its own outcome.
- **Firewall, Firmware updates, RAM protection, System snapshots and
  Remote login (SSH) now update the system before they install anything,**
  as every other item that installs packages does.
- **An app installed the ordinary way is no longer offered a second
  time from Flathub when Flatpak is missing.**
- **A layout file with impossible partition sizes is refused before a
  drive is touched.**
- **Sizes and dates now follow the language you choose on the first
  page,** not only your system's.
- **Opening Groundwork a second time says it is already open,** instead
  of starting a second window that could stop the first one's run.
- **Other users can no longer open Groundwork's state folder,** which
  holds its logs and your choices. (GRND-0090)
- **When the drives cannot be listed, the drive page says so,** instead
  of asking you to plug one in. The note on room to hibernate goes once
  you switch it on, and an encrypted swap reads as swap.
- **A software source you had switched off is switched back on,**
  instead of being added again and failing, for Packman, NVIDIA, OneUp,
  Ants Terminal and Claude Code. The shorter boot menu wait now also
  changes an indented setting line.
- **An item is skipped, saying why, when something it needs was left
  out of the run and could not be checked,** instead of running anyway.

## [0.4.0] - 2026-10-16

**Theme:** A drive ready for openSUSE.

### Added

- **Preparing a drive for installing openSUSE: Groundwork lays out a
  whole drive, or the free space beside Windows, then lists what to
  choose for each partition in the installer.** A drive in use cannot
  be chosen, and nothing is written until "I understand" is switched
  on. (GRND-0076)
- **Two developer switches: "Tools for Claude Code" installs ripgrep,
  Git and code checkers, and "tree-sitter" installs tree-sitter with
  grammars for common languages.** Tumbleweed and Slowroll get more
  grammars than Leap, which lacks some. Switching on Ants Terminal
  switches tree-sitter off, since Ants Terminal includes it, and the
  row says why. (GRND-0081)
- The first page and the README say that Groundwork is an independent
  project, not an official openSUSE or SUSE product, and not endorsed
  by the openSUSE Project or SUSE.

### Changed

- On a live system, started from a USB stick or a disc, Groundwork no
  longer checks or sets anything up, since nothing there lasts a
  restart; its first page says so (GRND-0077).

## [0.3.1] - 2026-10-15

**Theme:** A machine that keeps running.

### Added

- **Groundwork can now be installed as an openSUSE package, from its own repository for Tumbleweed, Slowroll and Leap 16.0.**

### Fixed

- **The message shown on an older Leap now names Slowroll too, beside Leap 16 and Tumbleweed.**

## [0.3.0] - 2026-10-13

**Theme:** A machine that keeps running.

### Added

- **OneUp: the author's one-window update app, offered beside openSUSE's own updates** (GRND-0074)
  On Tumbleweed and Leap 16.0, where its repository builds it.

- **Video acceleration on AMD graphics: Packman's video driver, so every common video format plays on the graphics card** (GRND-0062)
  Offered where AMD graphics is found.

- **Virtual machines: installs Virtual Machine Manager, on computers whose processor can run them** (GRND-0064)
  openSUSE's kvm_tools pattern: QEMU/KVM, libvirt and Virtual Machine
  Manager. It is ready after a restart.

- **Game controllers and GameMode** (GRND-0063)
  Steam can reach game controllers and VR headsets, and GameMode
  tunes the computer while a game runs. Where SELinux is on, its
  gaming policy stops it blocking Windows games.

- **Ants Terminal, set as the terminal** (GRND-0061)
  Installs Ants Terminal from its own software source, on Tumbleweed
  and Leap 16.0. On KDE Plasma it also becomes the terminal the
  desktop opens.

- **NumLock on at login** (GRND-0060)
  The number pad works straight away at the login screen. Offered
  where the login screen is SDDM; it takes effect the next time that
  screen appears.

- **Less eager swapping** (GRND-0059)
  Programs stay in memory longer before the computer moves them to
  disk (vm.swappiness 10, from the kernel's 60). A lower setting
  already in place is left alone.

- **The freeze recorder** (GRND-0058)
  A small protected service notes what is using memory whenever it
  runs short, in the journal and in /var/log/freeze-recorder.log, so
  the cause of a freeze can be found afterwards. The log drops its
  oldest lines first, so it stays small.

- **A shorter wait at the boot menu** (GRND-0057)
  The boot menu shows for 3 seconds, so the computer starts sooner,
  with time still to choose from it. Works with systemd-boot,
  grub2-bls and grub2. A menu that already waits 3 seconds or less,
  or is hidden, is left alone.

- **A 1 GB limit on the system log** (GRND-0056)
  The system's log keeps at most 1 GB and deletes its oldest entries
  first, so it can no longer fill a small drive. A limit of 1 GB or
  less that is already set is left alone.

- **Calmer wake from hibernation: maintenance jobs missed while asleep are spread over half an hour instead of all starting at once.** (GRND-0055)

- **Smoother spinning hard drives: every spinning drive uses the bfq scheduler, so the desktop stays smooth while one is busy.** (GRND-0054)

- **Emergency keyboard escape: every Alt+SysRq key on, so a frozen computer can be restarted cleanly.** (GRND-0053)
  A frozen computer can be restarted safely from the keyboard instead of the power button.

- **RAM protection: when memory runs short, the most memory-hungry app is closed before the desktop freezes.** (GRND-0052)
  When memory runs out, the desktop stays usable and the app using the most memory is closed, instead of the whole computer locking up.

- **Colour themes: the window follows the desktop's light or dark, and the first page offers others, high contrast among them.** (GRND-0050)
  The app can be dark, which is easier on light-sensitive eyes; it follows the desktop unless you choose otherwise.

### Changed

- **Media codecs now come from Packman's full repository, and the system is switched to Packman's builds** (GRND-0071)
  As opi does. A system set up with Packman Essentials alone reads
  "not done" until it is switched. ADR-0004 replaces ADR-0003.

- **Each item's choice is an on/off switch instead of a tick box.** (GRND-0069)
  The switch fills with the colour theme's accent when on, grows with the
  font, works from the keyboard, and screen readers still hear a checkable
  control named for the item.

### Fixed

- **The window stays on screen on Wayland, so Back, Next and Apply can be clicked** (GRND-0075)
  On a fresh install the window grew past the bottom of the screen
  from the second page on, hiding its buttons.

- **The update row no longer says "not done" beside "no updates were waiting".** (GRND-0051)
  It shows what the check found, in the window and in --check.

## [0.1.0] - 2026-10-10

**Theme:** Every level, from essentials to extras.

### Added

- **Languages nobody fluent has checked yet are labelled as drafts.** (GRND-0041)
  The language choice says so, and so does the first page while a draft
  is in use.

- **Translation files for fourteen languages, built into the app.** (GRND-0038)
  Each language is offered once it has been translated.

- **A step-by-step setup window: choose a language, pick items level by level, review, then apply with one password** (GRND-0008)
  Items start ticked only where they are essential and not yet done.
  Ticking an item ticks what it needs, and the row says why.

- **`groundwork --check` lists what is and is not set up, and changes nothing** (GRND-0005)

- **Setup runs as its own process that asks for the password once, re-checks each item first, and stops safely between items** (GRND-0006)

- **Groundwork's own password box, so it works on any desktop** (GRND-0007)

- **Essentials: system update, media codecs from Packman Essentials, Flatpak and Flathub** (GRND-0011)

- **Hardware support where it is needed: NVIDIA driver, laptop sound firmware, Broadcom Wi-Fi** (GRND-0014)

- **System setup and configuration: snapshots, firewall, firmware updates, laptop power, computer name, remote login, dual-boot clock** (GRND-0017)

- **Extras, each its own choice: popular apps from Flathub, gaming, developer tools, a backup tool, command-line programs, Microsoft fonts** (GRND-0025)

- **Language support, including right-to-left layouts** (GRND-0032)

- **A single-file AppImage that runs without installing anything first** (GRND-0012)

- **Items that accept a licence (the NVIDIA driver, Microsoft fonts) never start switched on.** (GRND-0039)
  You switch them on yourself, so nobody accepts a licence by accident.
