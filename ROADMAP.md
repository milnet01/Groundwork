<!-- ants-roadmap-format: 1 -->
<!-- Generated from the Ants Terminal roadmap store. Edit it with roadmap_log; hand edits are discarded by the next write. -->
<!-- ants-roadmap-id-high-water: GRND=260 -->
# Groundwork — Roadmap

> What is planned, in progress and shipped. [CHANGELOG.md](CHANGELOG.md)
> is the user-facing record of what shipped; released items stay here and
> flip to ✅.
>
> **Format:** `~/.claude/standards/roadmap-format.md`. Theme emojis
> (§ 3.4), priority bands (§ 3.5.2) and the full bullet field set (§ 3.5)
> are defined there and deliberately not restated here.

**Legend**

- ✅ Done · 🚧 In progress · 📋 Planned · 💭 Considered
- 🚫 Dropped (closed, not done)

## 0.1.0 — Every level, from essentials to extras

The first release: every level of the design, Essentials to Nice to
have, with the translations as drafts. The user chose on 2026-10-10 to
ship it all as 0.1.0 rather than as the four releases first planned.

- ✅ [GRND-0001] **Build skeleton: CMake, Qt 6, Qt Test, wired into the CI gate.**
  Serves S2 (the whole). C++20, Qt 6 Core and Widgets, CMake,
  Qt Test under CTest (design: The stack). Fill scripts/local-ci.sh's
  build and test legs; ci.yml installs the toolchain and calls the
  script, adding no step of its own.
  Overlaps every later item on CMakeLists.txt.
  Shipped 2026-10-02 in a00acec: local gate and GitHub run 37020573478
  both green, 2 tests.
  **Layman:** Sets up the empty program so it builds and its tests run on every push.
  Kind: chore.
  Source: design-2026-10-02.
  Lanes: build.

- ✅ [GRND-0002] **Core: read the system's identity and refuse unsupported systems.**
  Serves S2. Reads ID and VERSION_ID from /etc/os-release, never NAME
  or ID_LIKE (design: Which systems it runs on). Supported:
  opensuse-tumbleweed, opensuse-slowroll, opensuse-leap 16 or later.
  IDs from docs/research/2026-10-02-sources.md.
  Shipped 2026-10-02 in e555d58: local gate and GitHub run 37023262086
  both green. Each mode enforces the refusal in its own item.
  **Layman:** The app works out which openSUSE it is on, and says plainly if it can't help.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: core.
  Blocked-by: GRND-0001.

- ✅ [GRND-0003] **Core: item interface, command runner, file reader and check runner.**
  Serves S1. Items name read-only commands and files; Core runs them
  with a time limit and reads files through a reader whose root
  directory tests redirect (design: What may depend on what; What
  every part does the same way). Four check results: done, not done,
  not needed here, couldn't tell. Fake commands first on PATH in tests.
  Shipped 2026-10-02 in 12300f7: local gate and GitHub run 37021064015
  both green, 5 tests.
  **Layman:** The shared machinery every setup item uses to look at the system without changing it.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: core.
  Blocked-by: GRND-0001.

- ✅ [GRND-0004] **Core: default selection and dependency closure.**
  Serves S4 and S1. Only Essentials not done start on; the system
  update is switched on only as a dependency of an installing item
  (design: The levels). One rule, used by both the Wizard and the
  Worker.
  Shipped 2026-10-02 in 6d973ae: local gate and GitHub run 37023636302
  both green.
  **Layman:** Decides which items start ticked, and ticks anything an item needs first.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: core.
  Blocked-by: GRND-0003.

- ✅ [GRND-0005] **Check mode: print every item's state in a terminal.**
  Serves S1: run on this set-up machine, nothing starts switched on
  and every item it was set up with reports already done.
  Entry prints Core's results for the catalogue's checks.
  Shipped 2026-10-02 in 403776c: local gate and GitHub run 37024140249
  green. On the author's Tumbleweed it printed "Nothing would start
  switched on" (S1, for the items built so far).
  **Layman:** A command that shows what is and isn't set up, without changing anything.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: entry.
  Blocked-by: GRND-0002, GRND-0003.

- ✅ [GRND-0006] **Worker: root once, run steps, markers, stop, log.**
  Serves S2 and S1. sudo -A with a display, plain sudo on a terminal;
  every sudo, keep-alive included, started by the Worker itself (design: Root). Re-checks each item before
  applying, applies only on not done. zypper exit rule: 0, 100-103,
  106 succeed; 103 re-runs; 106 told to the user. Stops only between
  items, survives a closed output. Creates the Worker interface
  reference file: markers, command line, stop-file location.
  Borrows OneUp's lessons, not its code (ADR-0001).
  Shipped 2026-10-02 in dc75532: local gate and GitHub run 37025886274
  green, 12 end-to-end worker cases with fake sudo, zypper and flatpak.
  Real root runs come with GRND-0013. --lang is accepted; loading it
  waits for GRND-0032.
  **Layman:** The part that does the admin work, asks for the password once, and reports progress.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: worker.
  Blocked-by: GRND-0003.

- ✅ [GRND-0007] **Askpass mode: the app's own password box.**
  Serves S2 (one password prompt). Selected by an environment variable
  the Worker sets; sudo passes the prompt as the first argument
  (measured 2026-10-02). Shows sudo's own prompt, which names whose
  password it wants (root's, on Tumbleweed).
  Open (design gate loop 6, 2026-10-02): /usr/etc/sudoers has Defaults
  targetpw on Tumbleweed, so sudo asks for root's password. Check
  whether Leap 16 does the same, and whether a fresh Leap 16 can have no
  root password, which would bear on S2's one password prompt.
  Shipped 2026-10-02 in aa45a71: local gate and GitHub run 37026224446
  green. A real sudo -A prompt is first seen under GRND-0013; the open
  question on Leap 16's targetpw stays there too.
  **Layman:** A simple password window, so the app works on any desktop, not only KDE.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: gui, entry.
  Blocked-by: GRND-0006.

- ✅ [GRND-0008] **Wizard: level pages, rows, review page and run page.**
  Serves S3 and S4. Rows show each item's state and its plain-English
  sentence; toggles; dependencies switched on with the reason shown.
  Apply is unavailable with nothing switched on. Closing the window
  asks the Worker to stop. Follows the system font size and colours
  and works at large sizes; refuses to start as root.
  Shipped 2026-10-02 in 4caedef: local gate and GitHub run 37027912051
  green; pages checked by eye at 18 pt offscreen. Against the real
  Worker and sudo: GRND-0013.
  **Layman:** The step-by-step window: one page per level, a summary, then the progress page.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: gui.
  Blocked-by: GRND-0004, GRND-0006, GRND-0032.

- ✅ [GRND-0009] **Item: bring the system up to date.**
  Serves S2. zypper dup on Tumbleweed and Slowroll, zypper update on
  Leap; take the commands from current openSUSE docs when built.
  A dependency of every installing item; S1 does not count it.
  Shipped 2026-10-02 in f26a71d: local gate and GitHub run 37024548661
  green. The check never says done (a rootless check cannot see a dup);
  the apply first runs for real under GRND-0013.
  **Layman:** Updates the system before installing anything, so new software fits.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0010] **Item: Flatpak and Flathub.**
  Serves S2 and S1. Commands from https://flathub.org/setup/openSUSE.
  Rootless check: flatpak remotes.
  Shipped 2026-10-02 in 2488b45: local gate and GitHub run 37023886515
  green. The check is proven by tests and on the author's machine; the
  apply first runs for real under GRND-0013.
  **Layman:** Turns on the app store most modern Linux apps ship through.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0011] **Item: media codecs from Packman Essentials, including browser video.**
  Serves S2 (a video plays). ADR-0003: the Essentials repository, per
  the wiki; a system with the full Packman repository counts as done.
  Slowroll has its own Packman tree. Browser H.264 needs openh264 from
  codecs.opensuse.org (docs/research/2026-10-02-sources.md). Take
  commands from the live wiki when built.
  Shipped 2026-10-02 in 9866067: local gate and GitHub run 37025068071
  green. Correction: that commit body says the red check ran; it did not
  (the break failed to compile under -Werror, so no test ran). Re-run
  the same day with a compiling break: reusesAnExistingPackmanRepository
  failed, restored green. Commands come from the wiki's 2026-05-11
  snapshot; GRND-0013 checks them against the live page and on fresh
  systems.
  **Layman:** Makes videos and music play, including in the web browser.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0012] **AppImage build on the oldest supported system.**
  Serves S2. ADR-0002: runs on a fresh install with nothing installed
  first, so check whether the runtime needs FUSE or libfuse2 on a
  fresh Tumbleweed and Leap 16. Built on Leap 16, the oldest supported
  system (design: The stack).
  Shipped 2026-10-02 in d98e78f: local gate and GitHub run 37033646998
  green; the AppImage ran --version, --check and its window (on Xvfb) on
  the author's Tumbleweed. Found in a bare Tumbleweed container: it
  needs libGLX.so.0 (package libglvnd), which a bare container lacks;
  whether every fresh desktop install has it, and whether FUSE is
  present, is checked under GRND-0013.
  **Layman:** Packs the app into one file you download and double-click.
  Kind: package.
  Source: design-2026-10-02.
  Lanes: packaging.
  Blocked-by: GRND-0007, GRND-0008.

- ✅ [GRND-0013] **Release check: S1 to S4 on fresh Tumbleweed and Leap 16 machines.**
  Serves S1, S2, S3 and S4. On a fresh virtual machine of each: one
  button and one password complete the switched-on items and a video
  plays (S2); a second run starts nothing and changes nothing (S1);
  rows say what they would do (S3); levels in order, toggles obeyed
  (S4).
  Progress 2026-10-02: tests/realrun/run-in-container.sh ran the
  AppImage's Worker for real in fresh Tumbleweed and Leap 16.0
  containers (a normal user, passwordless sudo). On both: AUTH ok once;
  system-update, media-codecs and flathub ended ok; check mode then
  showed codecs and Flathub already done; ffmpeg lists h264 and hevc
  decoders; libavcodec comes from Packman. Leap's $releasever URL
  resolved. Found: the AppImage needs the desktop's X11, OpenGL and font
  libraries (libxcb, libGLX, libfontconfig and others, which AppImages
  leave to the system); a bare container lacks them. Still owed for S1
  to S4: fresh desktop VMs, with the Wizard, the real password box,
  FUSE, and a video playing.
  Decided 2026-10-07: the user chose two virtual machines (fresh
  Tumbleweed and fresh Leap 16 with a desktop, about 4 GB each), run one
  at a time, with the user looking at the screen for the visual checks.
  Progress 2026-10-08, Tumbleweed (snapshot 20261007, KDE, YaST
  default install, QEMU VM): S1, S2, S3, S4 pass. AppImage built from
  4eebc5f started with no setup. Defaults on: system update, media
  codecs; Flathub, VLC, snapshots, firewall, firmware already done;
  hardware rows greyed "not needed here". Switched on Computer name
  (gw-test) only; Ready-to-apply listed exactly those three. One
  password; all done in about 3 minutes. After: hostname gw-test,
  libavcodec from Packman, h264 and hevc decoders, sshd still disabled,
  no Flathub apps; an H.264 file played in VLC. Second run: nothing
  switched on, codecs and name "already done", update "No updates were
  waiting", Apply greyed out. Found: the AppImage lacks Qt's Wayland
  plugin (runs through XWayland); the password box shows sudo's raw
  "[sudo] password for root:" line.
  Resolved 2026-10-08, Leap 16.0 (Build178.27, KDE, Agama default
  install with the first user as sudo admin, QEMU VM): S1, S2, S3, S4
  pass. Defaults on: system update, media codecs, Flathub ("not added
  yet"); snapshots, firewall, firmware, VLC already done. Unticking the
  update also switched off codecs and Flathub, with a note saying why;
  Apply then said nothing is switched on. With the three on, one
  password (the user's own) finished all three: 391 updates, Packman
  codecs, Flathub. After: libavcodec61 and 62 from Packman, h264 and
  hevc decoders, flathub remote, hostname and sshd untouched; an H.264
  file played in VLC. Second run: nothing switched on, codecs and
  Flathub "already done", Apply greyed out. Both systems pass S1 to S4.
  Findings filed as GRND-0045 to GRND-0049.
  **Layman:** Tries the finished app on brand-new test machines to prove it works.
  Kind: test.
  Source: design-2026-10-02.
  Lanes: tests.
  Blocked-by: GRND-0005, GRND-0008, GRND-0009, GRND-0010, GRND-0011, GRND-0012.

- ✅ [GRND-0032] **Translation machinery: translatable strings, language choice, right-to-left layout.**
  Serves S3 and S4. Qt Linguist tools in CMake (translation sources
  under translations/); load the translation matching the system
  language, with a choice on the wizard's first page; right-to-left
  languages mirror the layout (design: What every part does the same
  way, Text). A pseudo-translation test proves every visible string is
  translatable. Qt's Linguist tools are not installed on the author's
  machine; installing them needs the root password.
  Started 2026-10-02 with the half that needs no Linguist tools:
  language loading and choice, right-to-left direction, and a
  pseudo-translation test. Building .ts/.qm files waits for
  qt6-linguist-devel (Main Repository OSS), which needs the user's root
  password.
  Shipped 2026-10-02 in 7b05c64: local gate and GitHub run 37026680184
  green. Building .ts/.qm files is its own item, GRND-0038, which waits
  for the Linguist tools.
  **Layman:** Lets the app show its words in other languages, including ones written right to left.
  Kind: implement.
  Source: user-request-2026-10-02.
  Lanes: build, core, gui.
  Blocked-by: GRND-0001.

- ✅ [GRND-0043] **README still holds the starter template text.**
  Found 2026-10-08 while answering the website session. README.md's
  one-line summary is the placeholder "One line: what this does, for
  whom." and its Status says "Just scaffolded. Nothing has been built".
  Write the real summary and status before the first release; the
  website page will be built from it.
  Resolved (2026-10-08): README.md now holds the real summary, status
  and usage. Install stays a placeholder until there is a release.
  **Layman:** The project's front page still says nothing has been built, which is no longer true.
  Kind: doc-fix.
  Source: in-session-2026-10-08.
  Lanes: docs.

- ✅ [GRND-0014] **Item: NVIDIA driver, offered only where an NVIDIA card is found.**
  Serves S2 and S3. Detect the card from /sys/bus/pci/devices without
  root. Driver generation by card (G06, G07 for Turing and newer) and
  the NVIDIA repository from SDB:NVIDIA_drivers and Stefan Dirsch's
  notes (docs/research/2026-10-02-sources.md). Leap 16.0 may already
  have it: the check must say so. With Secure Boot, the row says a key
  must be approved at the next restart. Other cards: not needed here.
  Shipped 2026-10-02 in c8cc4c5: local gate and GitHub run 37038762087
  green; package names proven by dry runs in Tumbleweed and Leap 16
  containers. Not run on a real NVIDIA card. Two decisions on the user's
  list: the licence accepted by a pre-ticked item, and Tumbleweed's
  current G07 version skew.
  **Layman:** Installs the right NVIDIA graphics driver, and warns about the extra step at the next restart.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0015] **Item: sound firmware, offered only where sound hardware needs it.**
  Serves S2. sof-firmware, per the openSUSE forum tips thread and
  SDB:Audio_troubleshooting (docs/research/2026-10-02-sources.md).
  The check must tell needed from not needed without root.
  Shipped 2026-10-02 in 5bae708: local gate and GitHub run 37037026258
  green; on the author's machine the check reads not needed here. Apply
  first runs for real on SOF hardware, which this machine is not.
  **Layman:** Fixes the common 'no sound on my laptop' problem after a new install.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0016] **Item: Broadcom Wi-Fi, offered only where a Broadcom card is found.**
  Serves S2. broadcom-wl comes from Packman; find out whether the
  Essentials repository carries it, since ADR-0003 adds only that.
  If it does not, the item says so rather than adding the full
  repository silently. Known to break after kernel updates
  (docs/research/2026-10-02-sources.md).
  Shipped 2026-10-02 in 6db56d0: local gate and GitHub run 37037627999
  green; on the author's machine the check reads not needed here. Apply
  first runs for real on a listed Broadcom chip.
  **Layman:** Gets Broadcom Wi-Fi cards working.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0039] **Licence-bearing items never start switched on.**
  Serves S4. GRND-0014 installs with --auto-agree-with-licenses (zypper
  aborts without it), and as designed an Essentials item that is not done
  starts ticked. Proposal: an item flag that keeps it off by default.
  Needs the user's yes and a one-line design change with its review
  (docs/design.md, The levels). Recommended 2026-10-02; waiting on the
  user's decision.
  Decided 2026-10-07: the user said yes. docs/design.md, The levels,
  amended the same day; the user ruled no review is required.
  Shipped 2026-10-07: Item::acceptsLicence(); Core's default selection
  skips such items and orderProblems() refuses a dependency on one.
  NVIDIA driver and Microsoft fonts set it. Tests in tst_selection,
  tst_nvidiaitem and tst_fontsitem, seen red before the change.
  **Layman:** The NVIDIA driver accepts NVIDIA's licence, so you would tick it yourself rather than find it pre-ticked.
  Kind: ux.
  Source: in-session-2026-10-02.
  Lanes: core, items.

- ✅ [GRND-0017] **Item: Btrfs snapshots are on.**
  Serves S1 and S3. snapper list-configs works without root (measured
  2026-10-02).
  Shipped 2026-10-02 in caa09cf: local gate and GitHub run 37039826131
  green; on the author's machine the check reads already done.
  **Layman:** Confirms the system can be rolled back if an update goes wrong.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0018] **Item: the firewall is on.**
  Serves S1 and S3. Check with systemctl is-active firewalld;
  firewall-cmd --state is not a reliable rootless check (measured
  2026-10-02).
  Shipped 2026-10-02 in 193f5fb: local gate and GitHub run 37035595316
  green; on the author's machine the check reads already done. Apply
  first runs for real under GRND-0013.
  **Layman:** Confirms the firewall is switched on, and offers to switch it on if not.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0019] **Item: firmware updates.**
  Serves S1 and S3. fwupdmgr get-updates runs without root
  (docs/research/2026-10-02-sources.md); whether refresh needs
  authentication is unverified.
  Shipped 2026-10-02 in 88e46b5: local gate and GitHub run 37039223504
  green; on the author's machine the check reads already done. Apply
  first runs for real where firmware updates wait.
  **Layman:** Checks for and installs firmware updates for the computer's hardware.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0020] **Item: laptop power settings, offered only where there is a battery.**
  Serves S3. TLP conflicts with power-profiles-daemon on openSUSE
  (https://linrunner.de/tlp/installation/opensuse.html); pick one
  and say why.
  Shipped 2026-10-02 in dff0338: local gate and GitHub run 37039533482
  green; on the author's desktop the check reads not needed here. Apply
  first runs for real on a laptop.
  **Layman:** Sets up battery-friendly power settings on laptops.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0021] **Item: the computer's name.**
  Serves S3 and S4. The first item that takes a value from the user,
  not only a toggle; the Wizard row needs a text field.
  Shipped 2026-10-02 in 61bdcdb: local gate and GitHub run 37040365830
  green; on the author's machine the check reads already done (AntsPC).
  Values reach the Worker through --set.
  **Layman:** Lets you give the computer a name of your choice.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items, gui.
  Blocked-by: GRND-0003, GRND-0008.

- ✅ [GRND-0022] **Item: remote login over SSH, off by default.**
  Serves S3. Leap 16.0 turns password root login over SSH off on new
  installs (release notes 3.5); keep that default.
  Shipped 2026-10-02 in 193f5fb: local gate and GitHub run 37035595316
  green; on the author's machine the check reads switched off, which is
  true there. Apply first runs for real under GRND-0013.
  **Layman:** Lets you switch remote login to this computer on or off.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0023] **Item: the clock setting, offered only where Windows is also installed.**
  Serves S3. https://itsfoss.com/wrong-time-dual-boot/ describes the
  problem; the check must find a Windows install without root.
  Shipped 2026-10-02 in 77b7dee: local gate and GitHub run 37036031656
  green; on the author's machine the check reads not needed here. The
  Linux-side fix is a user decision on the list.
  **Layman:** Stops the clock being wrong after switching between Linux and Windows.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0024] **Final page: offer to open OneUp when it is installed.**
  Serves S2 (the run ends cleanly). Design: The levels.
  Shipped 2026-10-02 in 9e59e60: local gate and GitHub run 37036466994
  green.
  **Layman:** After setup, points you to OneUp to keep the computer up to date.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: gui.
  Blocked-by: GRND-0008.

- ✅ [GRND-0025] **Item group: everyday apps.**
  Serves S3 and S4. Each app its own toggle. Choose Flathub or the
  vendor's repository per app and say why in the item; opi's targets
  list the common asks (https://github.com/openSUSE/opi).
  Shipped 2026-10-02 in 9679a25: Chrome, Brave, VLC, Discord, Zoom,
  Spotify from Flathub; local gate and GitHub run 37041400283 green. The
  list is on the user's decision list.
  **Layman:** Offers popular apps such as other web browsers, chat and office programs.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0026] **Item group: gaming.**
  Serves S3 and S4.
  Shipped 2026-10-02 in 9679a25: Steam and Bottles from Flathub.
  **Layman:** Offers Steam and other gaming tools.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0027] **Item group: developer tools.**
  Serves S3 and S4.
  Shipped 2026-10-02 in 9679a25: gcc, gcc-c++ and make; VSCodium from
  Flathub.
  **Layman:** Offers common programming tools.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0028] **Item: a backup tool for the user's own files.**
  Serves S3 and S4.
  Shipped 2026-10-02 in 9679a25: Déjà Dup from Flathub.
  **Layman:** Offers a tool to back up your documents and photos, which system snapshots do not cover.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0029] **Item: Microsoft-compatible fonts.**
  Serves S3 and S4. fetchmsttfonts is in Tumbleweed and was not found
  in Leap 16.0's main repository: not needed here there, unless
  another source is found.
  Shipped 2026-10-02 in b7f7668: local gate and GitHub run 37040782797
  green; on the author's machine the check reads not done (no Arial
  there).
  **Layman:** Installs fonts like Arial and Times New Roman so documents and websites look right.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0030] **Item group: handy command-line programs.**
  Serves S3 and S4.
  Shipped 2026-10-02 in 9679a25: htop, 7-Zip, Git, fastfetch.
  **Layman:** Offers a short list of useful small programs, each with its own switch.
  Kind: implement.
  Source: design-2026-10-02.
  Lanes: items.
  Blocked-by: GRND-0003.

- ✅ [GRND-0038] **Build translation files with Qt's Linguist tools, locally and on GitHub.**
  Serves S3. Extract strings into translations/*.ts and compile .qm
  files into the program's resources at :/i18n, which
  core/translations.cpp already reads. Install the tools in ci.yml too.
  qt6-linguist-devel 6.11.2 installed here on 2026-10-07.
  Shipped 2026-10-07: translations/groundwork_<code>.ts for af ar de es
  fr he hi ja ko pt xh zh_CN zu, compiled by lrelease into Core's
  resources at :/i18n; update_translations refreshes them. A language is
  offered only when its .qm is non-empty. Found and fixed: main.cpp,
  systemidentity.cpp, packman.cpp and appitems.cpp strings were extracted
  under the wrong context or none. tst_translations checks the files match
  the source and every looked-up context. Verified: gate 28/28 here;
  Ubuntu 24.04 (Qt 6.4.2) 28/28; Leap 16.0 release build.
  **Layman:** Sets up the tools that turn translated text into files the app can load.
  Kind: implement.
  Source: split-from-GRND-0032-2026-10-02.
  Lanes: build, translations.

- ✅ [GRND-0041] **Unchecked translations are marked as drafts.**
  Serves S3. docs/design.md, Text: a translation no native speaker has
  checked ships marked as a draft, on the first page's language choice
  and on that page when it is the language in use. The user checks
  Afrikaans; the rest ship as drafts (user's decision, 2026-10-07).
  Resolved (2026-10-08): the language choice shows "(draft)" after an
  unchecked language, and the first page carries a notice when one is in
  use. The checked list lives in core/translations.cpp and is empty until
  the user approves Afrikaans.
  **Layman:** Languages nobody fluent has checked yet are labelled as drafts, so people know.
  Kind: implement.
  Source: user-request-2026-10-07.
  Lanes: translations, gui.

- ✅ [GRND-0042] **Bold Chinese, Japanese and Korean text is smeared.**
  Seen 2026-10-08 on screenshots from demoreel (zh_CN, zh_TW, ko worst;
  Japanese kana look clean). Item titles, which the wizard draws bold,
  come out as heavy blobs, e.g. "媒体解码器"; disabled titles such as
  "音频固件" are close to unreadable. Body text is fine.
  The installed fonts are variable fonts (NotoSansCJK*-VF.otf) whose
  Bold instance fontconfig lists, so the likely cause is Qt faking bold
  on fallback glyphs instead of using that instance. Unverified; find
  the cause before choosing a fix.
  Located (2026-10-08): the lead above is wrong. Qt 6.11.2 does use
  the font's real Bold instance, then thickens it again with its own
  fake bold. A probe drawing "Noto Sans CJK SC" at 13 px measured ink
  482/655/773/1205/1311 for Light/Regular/Medium/Bold/Black; with
  QT_NO_SYNTHESIZED_BOLD=1 Bold and Black fall to 919/1052 and look
  crisp, the rest unchanged. Same with the family named directly, so
  the fault is in Qt's drawing, not in font fallback. The wizard's one
  bold site is ItemRow::applyFontScale (src/gui/itemrow.cpp).
  Side note: with no language hint, Chinese text fell back to Noto Sans
  CJK KR, not SC; not yet checked inside the wizard.
  Resolved (2026-10-08): main() sets QT_NO_SYNTHESIZED_BOLD through
  gw::useFontsOwnBold(), so Qt draws the font's own Bold and no more.
  tst_boldtext fails when bold Chinese text has 1.6 times Regular's
  ink or more (1.84 before the fix). A demoreel picture of the zh_CN
  options page shows the titles clean.
  **Layman:** Bold titles in Chinese, Japanese and Korean look blurred and heavy, and greyed-out ones are hard to read.
  Kind: fix.
  Source: in-session-2026-10-08.
  Lanes: translations, gui.

- ✅ [GRND-0044] **Chinese text may be drawn with the Korean font's letter shapes.**
  Seen 2026-10-08 in a probe program while locating GRND-0042: with
  no language hint, Qt drew Chinese text with Noto Sans CJK KR rather
  than SC. Some shared characters are drawn differently in each. Not
  yet checked inside the wizard, which runs with a language chosen.
  Check which CJK font the wizard picks in zh_CN, zh_TW and ja.
  Resolved (2026-10-08): confirmed. Qt picks the face for shared
  characters from the system's LANG; QLocale::setDefault does not
  change it, so an English system drew zh_CN, zh_TW and ja with the
  Korean face. A fallback face is also kept per family for the whole
  run, so a second CJK language got the first one's shapes.
  gw::fontFor() now puts the language's Noto Sans CJK face first, and
  the wizard sets it as the application font for those languages
  only. tst_boldtext became tst_cjktext and checks all four faces in
  one run. Latin words in those languages now use the CJK face's
  Latin letters, as a Chinese desktop does. After choosing one of them,
  a live change to the system font may not be followed until restart;
  not tested.
  **Layman:** Some Chinese characters may show in their Korean shape, which a Chinese reader would notice.
  Kind: investigate.
  Source: in-session-2026-10-08.
  Lanes: translations, gui.

- ✅ [GRND-0045] **Bundle Qt's Wayland plugin in the AppImage.**
  Found in GRND-0013 on Tumbleweed (Plasma on Wayland): the terminal
  printed Qt's "Could not find the Qt platform plugin wayland" and the
  wizard ran through XWayland. It worked, but the AppImage carries no
  wayland platform plugin.
  Resolved (2026-10-10): the AppImage now carries Qt's wayland platform
  plugins and its shell, decoration and graphics plugins. Checked on a
  headless weston: Qt reported loading the wayland plugin, no errors.
  **Layman:** On Wayland desktops the app runs through the older X11 route instead of natively.
  Kind: package.
  Source: release-check-2026-10-08.
  Lanes: packaging.

- ✅ [GRND-0046] **Say the password prompt in plain words, not sudo's raw line.**
  Found in GRND-0013: under "Groundwork needs administrator rights"
  the box shows sudo's own prompt, "[sudo] password for root:" on
  Tumbleweed and "[sudo] password for tester:" on Leap 16. Tumbleweed
  wants root's password, Leap the user's own, so the plain words should
  say which.
  Resolved (2026-10-10, f829538): sudo -p %p passes only whose
  password it wants; the box says it in plain words.
  **Layman:** The password box shows a technical line like "[sudo] password for root:".
  Kind: ux.
  Source: release-check-2026-10-08.
  Lanes: gui.

- ✅ [GRND-0047] **Clear the "Switched off because it needs" note when the needed item is switched back on.**
  Found in GRND-0013 on Leap 16: unticking "Bring the system up to
  date" switched off Media codecs and Flathub with the note "Switched
  off because it needs Bring the system up to date." Ticking the
  update again left both off, and the note stayed, even after Media
  codecs was ticked again by hand.
  Resolved (2026-10-10, 9e5bec8): the note clears once the item it
  names, or the row itself, is switched back. Codecs stays off when the
  update is re-ticked, as design.md says; only the stale note was wrong.
  **Layman:** A row can say it was switched off for a reason that no longer holds.
  Kind: fix.
  Source: release-check-2026-10-08.
  Lanes: gui.

- ✅ [GRND-0048] **Tell the user when a restart is suggested after updates.**
  Found in GRND-0013 on Leap 16: the update installed 391 packages and
  zypper said "Reboot is suggested" because core libraries changed.
  That line appears only under Show details; the summary says "All
  done."
  Resolved (2026-10-10, b95f0e4): after a run that changed anything,
  the Worker asks zypper needs-rebooting; on 102 the run page says a
  restart is suggested.
  **Layman:** After a big update the app says "All done" without saying a restart would be wise.
  Kind: ux.
  Source: release-check-2026-10-08.
  Lanes: gui, core.

- ✅ [GRND-0049] **Open the wizard large enough to show a level's rows without scrolling.**
  Found in GRND-0013: at its opening size on a 1280x960 screen the
  Essentials page showed two of its six rows; maximised, all fit.
  Resolved (2026-10-10, 19826ef): on the first level page shown, the
  window grows to fit the fullest level's rows, within the screen.
  Not yet seen on a real desktop (2026-10-10): demoreel's display
  maximises every window, and weston-screenshooter hung on a headless
  weston. tst_wizard's aLevelsRowsShowWithoutScrolling is the only proof.
  Look at it on the next VM or desktop check.
  **Layman:** The window opens small, so most choices on a page are hidden until you scroll.
  Kind: ux.
  Source: release-check-2026-10-08.
  Lanes: gui.

## 0.2.0 — Checked languages and colour themes

Translations, asked for by the user on 2026-10-02: Asian and right-to-left
languages, and Afrikaans. The machinery and every draft ship in 0.1.0;
each translation item here closes once its check is done. Colour themes
were added on 2026-10-10 (GRND-0050).

- 🚧 [GRND-0033] **Translation: Afrikaans.**
  Serves S3. The user is South African and can check this one.
  Progress (2026-10-07): every string has an Afrikaans draft (e7dd36e);
  waits for the user's check before it ships as checked. Found and fixed
  on the way: counted sentences had one form, so counts above one showed
  English in every language (d13308d); Qt has no Afrikaans button words,
  so the app now labels its own buttons (e7dd36e).
  Progress (2026-10-08): the user checked A to E with Gemini and sent
  wording (applied, 70802b1, 831fcfc); F to T went through Gemini in the
  user's Chrome (0a2bef0). User's decisions: informal "jy"; "OK" stays
  "OK"; the name stays "Groundwork"; "opdatering" for update everywhere;
  progress messages as "Besig om ... te ..."; Afrikaans KEEPS its draft
  mark until a fluent person reads it, since Gemini and Claude are not
  native speakers. Done means: that read, then add "af" to kChecked in
  src/core/translations.cpp and flip this item.
  Progress (2026-12-23): machine-checked by Gemini, DeepSeek and Qwen;
  reviewed fixes applied (7ad261d, aab0513). Languages stay drafts: a machine check is not a fluent read.
  **Layman:** The whole app in Afrikaans.
  Kind: implement.
  Source: user-request-2026-10-02.
  Lanes: translations.
  Blocked-by: GRND-0032, GRND-0008, GRND-0038.

- 🚧 [GRND-0034] **Translations: Arabic and Hebrew, right to left.**
  Serves S3 and S4. Proves the mirrored layout on every page.
  Progress (2026-10-08): both drafted by Claude and filled. Arabic is
  Modern Standard; Hebrew instructions use the infinitive so they
  address no gender. Mirrored layout checked by picture on all six
  wizard pages, both languages, up to the review page. Lines starting
  with Latin text got a right-to-left mark (CLAUDE.md, Translations).
  Next: the Gemini check, which has not run yet.
  Gemini check (2026-10-08, Gemini 3.1 Pro): Arabic took four plural
  fixes (11 and up count with a singular noun, so the verb agrees in the
  singular); Hebrew took two rewordings. Rejected: dropping "יש" before
  instructions, and %n in place of "one" in Hebrew singulars. Still
  drafts until a native speaker reads them.
  **Layman:** The app in Arabic and Hebrew, laid out right to left.
  Kind: implement.
  Source: user-request-2026-10-02.
  Lanes: translations, gui.
  Blocked-by: GRND-0032, GRND-0008, GRND-0038.

- 🚧 [GRND-0035] **Translations: Chinese (Simplified and Traditional), Japanese and Korean.**
  Serves S3. Check that a fresh install shows these scripts; if a font
  is missing, the app says so rather than showing empty boxes.
  Traditional Chinese (zh_TW, as read in Taiwan and mostly in Hong Kong)
  added at the user's request on 2026-10-08. Written Cantonese was not
  chosen: software uses standard written Chinese. Font check: this
  openSUSE install has no Chinese, Japanese, Korean or Hindi font, and
  the default "fonts" pattern installs none.
  Progress (2026-10-08): zh_CN, zh_TW, ja and ko drafted by Claude
  (d387222); full gate passed. The no-font test's disabled branch now
  runs and was proved red once. Gemini check still owed: Pro was busy
  and the request failed twice.
  Progress (2026-10-08, later): Gemini 3.1 Pro tried on zh_CN; it
  answered "Sorry, something went wrong", then an empty reply. Stopped
  after two. CJK fonts are now installed, so the four can be read on screen.
  Progress (2026-10-08, 14:35): Pro tried twice more on zh_CN. First
  reply came from a fallback model ("Pro is in high demand ... Another
  model was used"), so not counted; the retry gave no reply in 5.5
  minutes. Gemini check still owed. Looked on screen instead: welcome
  page and all four options pages draw in zh_CN, zh_TW, ja and ko, every
  character shown, nothing clipped. One fault found: bold CJK text is
  smeared (GRND-0042).
  Progress (2026-12-23): machine-checked by Gemini, DeepSeek and Qwen;
  reviewed fixes applied (7ad261d, aab0513). DeepSeek's reply for the
  last ko and zh_CN parts is still owed. Languages stay drafts: a machine check is not a fluent read.
  **Layman:** The app in Chinese, Japanese and Korean.
  Kind: implement.
  Source: user-request-2026-10-02.
  Lanes: translations.
  Blocked-by: GRND-0032, GRND-0008, GRND-0038.

- 🚧 [GRND-0036] **Translation: Hindi.**
  Serves S3. Same font check as the East Asian item.
  Progress (2026-10-08): Hindi drafted by Claude, marked draft; full gate
  passed. Noto Devanagari and CJK fonts installed, with the user's leave.
  Gemini check owed: Pro failed twice today on zh_CN, so all checks
  (zh_CN, zh_TW, ja, ko, hi) wait for one batch.
  Progress (2026-10-08, 14:55): looked on screen. Welcome page and
  options pages draw in Hindi, every character shown, nothing clipped.
  Gemini check still owed: Pro failed every try today.
  Progress (2026-12-23): machine-checked by Gemini, DeepSeek and Qwen;
  reviewed fixes applied (7ad261d, aab0513). Languages stay drafts: a machine check is not a fluent read.
  **Layman:** The app in Hindi.
  Kind: implement.
  Source: user-request-2026-10-02.
  Lanes: translations.
  Blocked-by: GRND-0032, GRND-0008, GRND-0038.

- 🚧 [GRND-0037] **Translations: German, French, Spanish and Portuguese.**
  Serves S3.
  Progress (2026-10-08): all four drafted by Claude and filled. German uses "Sie",
  French "vous", Spanish (Spain) "tú", Portuguese is Brazilian (the file's
  pt_BR) with "você". Each ships marked draft; a Gemini check is next.
  Gemini check (2026-10-08), all four: German took three rewordings
  (one rejected: it named Google's browser "Google"); French and Spanish
  needed none; Portuguese took "em andamento…" for "working…". Still
  drafts until a native speaker reads them.
  **Layman:** The app in four widely used European languages.
  Kind: implement.
  Source: user-request-2026-10-02.
  Lanes: translations.
  Blocked-by: GRND-0032, GRND-0008, GRND-0038.

- 🚧 [GRND-0040] **Translations: isiZulu and isiXhosa.**
  Serves S3. Added at the user's request on 2026-10-07.
  Progress (2026-10-08): isiZulu and isiXhosa drafted by Claude, marked
  draft; full gate passed. Choices are in each table's header comment
  (tr_zu.py, tr_xh.py in the handoff tools folder). Gemini check owed,
  batched with zh_CN, zh_TW, ja, ko and hi.
  Progress (2026-10-08, 14:55): looked on screen. Welcome page and
  options pages draw in isiZulu and isiXhosa; the long lines fit and
  nothing is clipped. Gemini check still owed: Pro failed every try
  today.
  Progress (2026-12-23): machine-checked by Gemini, DeepSeek and Qwen;
  reviewed fixes applied (7ad261d, aab0513, 0e01a33). DeepSeek's reply
  for the last zu and xh parts is still owed. Languages stay drafts: a machine check is not a fluent read.
  **Layman:** The app in isiZulu and isiXhosa.
  Kind: implement.
  Source: user-request-2026-10-07.
  Lanes: translations.
  Blocked-by: GRND-0032, GRND-0008, GRND-0038.

- ✅ [GRND-0050] **Offer colour themes, dark ones and high contrast among them, following the desktop unless one is chosen.**
  The user asked on 2026-10-10: they are partially sighted, light
  sensitive, and prefer dark mode. Decided that day: the window opens
  dark when the desktop is dark, light otherwise, and the first page
  offers Light / Dark / Follow desktop to override it. It goes in the
  release after 0.1.0, not in 0.1.0.
  Widened (2026-10-10, user): more themes than light and dark,
  matching the user's other projects. Survey that day: the names most
  shared are Follow system, Light, Dark, High contrast light and dark,
  Midnight, Emerald, Nord, Dracula, Solarized Dark, Gruvbox, Monokai,
  Tokyo Night and Catppuccin. The C++ source to copy from is
  Ants_Terminal's src/themes.h and src/themes.cpp (eleven named themes,
  a contrast check, follow-desktop wiring in mainwindow.cpp). The
  contrast-tuned palettes, high-contrast pair included, are in
  LocalWebServerManager's src/lwsm/theme.py (Python, values reusable).
  Resolved (2026-10-10): the first page offers Colours under Language:
  Follow the desktop (the default), Light, Dark, High contrast light
  and dark, Midnight, Emerald, Nord, Dracula, Solarized Dark, Gruvbox,
  Monokai, Tokyo Night and Catppuccin Latte. Following a dark desktop
  whose Qt colours are light uses the Dark theme. The choice lasts for
  the run, like the language, and reaches the password box.
  tst_themes checks every theme's text at 4.5:1 (7:1 for high
  contrast); it caught Catppuccin Latte's blue, now darkened.
  Seen on demoreel's display 2026-10-10: dark by default, High
  contrast dark switched in place. Not yet seen: the AppImage on a dark
  desktop, and the password box in a chosen theme.
  **Layman:** The app can be dark, which is easier on light-sensitive eyes; it follows the desktop unless you choose otherwise.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: gui.

- ✅ [GRND-0051] **Drop "not done" from the update row, which read as a contradiction beside "no updates were waiting".**
  Seen in the 0.1.0 Essentials screenshot by the website session: "not
  done — No updates were waiting at the last refresh of the software
  sources." The update is a preparation and is always not done by
  design, so the word says nothing there. Its row, and check mode's
  line, now show the detail alone.
  Resolved (2026-10-10): core's stateLine() now builds the line for
  both the row and check mode; a not-done preparation shows its detail
  alone.
  Owed at the next release: send the website session a fresh Essentials
  screenshot showing the new wording (promised 2026-10-10).
  **Layman:** The update row no longer says "not done" while also saying no updates are waiting.
  Kind: ux.
  Source: website-session-2026-10-10.
  Lanes: gui, core.

## 0.3.0 — A machine that keeps running

Simple on/off items drawn from the owner's own machine (decided 2026-10-10):
they keep a computer responsive, tidy and ready for games, and set Ants Terminal
as the terminal.

- ✅ [GRND-0052] **Item: RAM protection, so a full memory closes the greediest app before the desktop freezes.**
  From the owner's machine (SYSTEM_OPTIMISATIONS.md, section 10):
  systemd-oomd enabled, the memory controller delegated to the user
  session, a memory floor and higher CPU and I/O weight for the
  desktop's session.slice, and app.slice made the only kill candidate.
  On Tumbleweed systemd-oomd came from systemd-experimental; check
  that and Leap 16 when built. The user called this the main ask.
  Resolved (2026-10-10): memoryitem.cpp, on the System setup page.
  systemd-oomd is in systemd-experimental on both Tumbleweed (rpm -qf,
  this machine) and Leap 16.0 (its oss repository lists it). The
  desktop's memory floor scales: 2G from 8 GiB, 1G from 4 GiB, else
  512M. The check reads any .conf file in the drop-in folders, so
  protection set up by hand counts: check mode says "already done" on
  the owner's machine. New for every item: a step may carry text for
  its command's input, and writeFileStep writes a file with dd.
  Not yet run for real on a fresh machine.
  **Layman:** When memory runs out, the desktop stays usable and the app using the most memory is closed, instead of the whole computer locking up.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0053] **Item: the emergency keyboard escape, Alt+SysRq, fully on.**
  From SYSTEM_OPTIMISATIONS.md, section 8: kernel.sysrq = 1 in a
  sysctl.d file. The distro default was 184, which leaves out sync,
  unmount, reboot and the OOM kill.
  Resolved (2026-10-10): sysrqitem.cpp, on the System setup page.
  Correction to the note above: by the kernel's bit list (repeated in
  /usr/lib/sysctl.d/50-default.conf), 184 has sync, unmount and reboot;
  it lacks the keyboard (R), signals (E, I) and the OOM kill (F). The
  check counts 1, or any mask holding 4+16+32+64+128. It writes
  /etc/sysctl.d/99-groundwork-sysrq.conf, which sorts after
  50-default.conf, then runs sysctl -p on it. Check mode on the owner's
  machine says "already done". Not yet run for real on a fresh machine.
  **Layman:** A frozen computer can be restarted safely from the keyboard instead of the power button.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0054] **Item: a smoother scheduler for spinning hard drives.**
  Generalised from SYSTEM_OPTIMISATIONS.md, section 9, which set BFQ
  on one SMR drive by serial. Here: a udev rule setting bfq on every
  drive whose queue/rotational is 1; SSDs keep their scheduler.
  Offered only where a spinning drive is found.
  Shipped 2026-10-10: DiskSchedulerItem writes
  /etc/udev/rules.d/60-groundwork-iosched.rules, matching whole sd*
  disks with queue/rotational 1, then reloads udev and triggers a
  change on the spinning drives. Optical and loop devices also report
  rotational, so only sd* counts. Not needed where no spinning drive is
  found. tst_diskscheduleritem.
  **Layman:** While a slow hard drive is busy, the desktop stays smooth.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0055] **Item: calmer wake from hibernation, with maintenance timers spread out.**
  From SYSTEM_OPTIMISATIONS.md, section 3: RandomizedDelaySec=30min
  drop-ins on the catch-up-prone daily and weekly timers (snapper,
  logrotate, backup-rpmdb, backup-sysconfig and the like). Name only
  timers that exist on the machine.
  Shipped 2026-10-10: WakeItem adds a RandomizedDelaySec=30min
  drop-in (99-groundwork-spread.conf) only to listed timers that have
  no delay. backup-rpmdb, backup-sysconfig and check-battery already
  ship 2h and logrotate 1h, so the notes' 30min drop-ins shortened
  them; this item never does. packagekit-background added to the list
  (no delay, observed in the storm). tst_wakeitem.
  **Layman:** After waking, the computer no longer runs every missed maintenance job at once and slows to a crawl.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0056] **Item: cap the system log at 1 GB.**
  From SYSTEM_OPTIMISATIONS.md, section 11: a journald.conf.d drop-in
  with SystemMaxUse=1G, SystemKeepFree=2G, SystemMaxFileSize=128M and
  MaxRetentionSec=3month. Check journald's real default when built;
  the notes' 10% figure is unverified.
  Shipped 2026-10-10: LogCapItem writes
  /etc/systemd/journald.conf.d/99-groundwork-log-cap.conf with the
  four settings, then restarts systemd-journald (restart, not reload:
  journald reloads on SIGHUP only from systemd 258). Done when the
  SystemMaxUse systemd would use is 1G or less, read from journald.conf
  and its drop-ins in systemd's order. journald's real default is 10%
  of the filesystem capped at 4G (journald.conf(5), systemd 261), so
  the notes' "~20 GB here" was wrong. The notes' Storage=persistent
  was left out: not part of this item. tst_logcapitem.
  **Layman:** The system's log can no longer grow large enough to fill a small drive.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0057] **Item: a shorter wait at the boot menu.**
  From SYSTEM_OPTIMISATIONS.md, section 6: sdbootutil set-timeout 3,
  from 8. Find the right command for each bootloader openSUSE installs
  (systemd-boot, grub2-bls, grub2) when built.
  Shipped 2026-10-10: BootMenuItem reads LOADER_TYPE from
  /etc/sysconfig/bootloader. systemd-boot and grub2-bls: the wait is
  the firmware variable LoaderConfigTimeout (anyone can read it);
  without it the wait is on the root-only EFI partition, which nothing
  here can read (the Worker runs as the user too), so the item reads
  not done and the apply sets the variable; apply is `sdbootutil
  set-timeout 3`, which
  also updates TPM predictions. grub2 and grub2-efi: GRUB_TIMEOUT in
  /etc/default/grub (5 when absent), set by sed, then grub2-mkconfig.
  Done at 0 to 3 seconds or a hidden menu. The owner's machine
  (grub2-bls) already has 3. tst_bootmenuitem.
  **Layman:** The computer starts a few seconds faster, with the boot menu still reachable.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0058] **Item: the freeze recorder, which notes what was using memory before a freeze.**
  From SYSTEM_OPTIMISATIONS.md, section 11: a protected service
  sampling memory and I/O pressure every 10 s, logging only when
  pressure rises, to the journal and a size-capped file under
  /var/log. Its script must ship inside Groundwork; no shell steps.
  Shipped 2026-10-10: FreezeRecorderItem writes the script,
  src/items/freeze-recorder.sh (built in at :/items), to
  /usr/local/bin/freeze-recorder and the owner's hardened unit to
  /etc/systemd/system/freeze-recorder.service, then daemon-reload,
  enable and restart. Same file names as the owner's, so the owner's
  machine reads done. Changes from the owner's script: it covers every
  logged-in user, not only uid 1000, and PROC lets the test feed fixed
  readings. The gate now shellchecks src/*.sh. tst_freezerecorderitem
  runs the script once under fixed pressure, calm and ring trimming.
  **Layman:** If the computer freezes, a small log shows afterwards what was eating its memory.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0059] **Item: less eager swapping.**
  From the owner's machine: vm.swappiness=10 in a sysctl.d file,
  from 60. Chosen by the user over the recommendation to leave it
  out (2026-10-10).
  Shipped 2026-10-10: SwappinessItem reads /proc/sys/vm/swappiness;
  done at 10 or lower. Apply writes
  /etc/sysctl.d/99-groundwork-swappiness.conf and runs sysctl -p on
  it, as SysrqItem does. The owner's machine reads done (its own
  99-claude-tuning.conf sets 10). tst_swappinessitem.
  **Layman:** The computer keeps programs in memory longer before moving them to disk.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0060] **Item: NumLock on at login.**
  From the owner's set-up script: Numlock=on in /etc/sddm.conf.d.
  Offered only where SDDM is the login screen.
  Shipped 2026-10-10: NumlockItem, in Configuration. SDDM is the
  login screen when /etc/alternatives/default-displaymanager points at
  sddm (openSUSE's way) or display-manager.service at sddm.service.
  Reads [General] Numlock= in SDDM's order (sddm.conf(5): system
  folder, /etc/sddm.conf.d, /etc/sddm.conf; default none). Apply
  writes /etc/sddm.conf.d/99-groundwork-numlock.conf; no SDDM restart,
  which would end the session. The owner's machine reads done.
  tst_numlockitem.
  **Layman:** The number pad works straight away at the login screen.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0061] **Item: Ants Terminal, set as the terminal.**
  The owner's own terminal, offered to everyone (user, 2026-10-10).
  Installed from its OBS repository, home:milnet:ants-terminal, which
  builds for Tumbleweed and Leap 16 (Ants Terminal README, Install).
  Setting it as the desktop's terminal runs as the user, not root.
  Shipped 2026-10-10: AntsTerminalItem, in Nice to have. Repository
  home:milnet:ants-terminal, openSUSE_Tumbleweed or openSUSE_Leap_16.0
  (checked 2026-10-10: Slowroll and Leap 16.1 answer 404, so those read
  not needed). A repository already pointing there is reused; the key
  is trusted at refresh, as with Packman. On KDE (kwriteconfig6
  present), two user steps set kdeglobals [General]
  TerminalApplication=ants-terminal and
  TerminalService=za.co.antsprojectshub.AntsTerminal.desktop, and the
  check requires the latter. The owner's machine reads not done: it
  runs a development build, not the package. tst_antsterminalitem.
  **Layman:** Installs Ants Terminal and makes it the terminal the desktop opens.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0062] **Item: video acceleration on AMD graphics.**
  From the owner's machine: Mesa's VA-API driver for radeonsi.
  Offered only where an AMD graphics card is found. Check what the
  media codecs item already brings in from Packman.
  Finding 2026-10-10, before building: the codecs item brings in no
  Mesa package. Packman's Mesa-libva, the one that decodes H.264 and
  HEVC, is only in the full Packman repository; Essentials carries no
  Mesa package (checked against both repositories' package lists).
  ADR-0003 rules the full repository out. openSUSE's own Mesa-libva
  leaves those formats out. Waiting on the user: openSUSE's driver
  only, an ADR-0003 exception for Mesa, or drop the item.
  Shipped 2026-10-12, under ADR-0004: AmdVideoItem, Essentials, after
  NVIDIA. Offered where a PCI device of vendor 0x1002 has a display
  class (0x03...). Depends on media-codecs, whose dup switches Mesa to
  Packman's builds; then installs Mesa-libva --from the Packman alias
  with --allow-vendor-change. Done when Mesa-libva's vendor names
  Packman. Check mode on the owner's machine: already done. Not run
  here: an install on a fresh system. tst_amdvideoitem.
  **Layman:** Videos play using the graphics card, which is smoother and saves power.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0063] **Item: gaming additions — game controllers, and SELinux's gaming policy.**
  Adds to the gaming group (GRND-0026, which installs Steam and
  Bottles from Flathub). Flatpak Steam needs the host's controller
  rules (steam-devices). Where SELinux is enforcing, the owner's
  machine has selinux-policy-targeted-gaming. GameMode too, if Flatpak
  Steam can use the host's.
  Shipped 2026-10-10: GamingExtrasItem, after Bottles. Installs
  steam-devices and gamemoded, plus selinux-policy-targeted-gaming
  where /sys/fs/selinux/enforce reads 1; all from openSUSE's main
  repository. GameMode: the daemon is the gamemoded package (gamemode
  holds only the tools). Flatpak apps reach it through the portal's
  org.freedesktop.portal.GameMode interface, which this machine's
  portal offers; that Flatpak Steam uses it end to end was not run
  here (Flatpak Steam is not installed). tst_gamingextrasitem.
  **Layman:** Game controllers work in Steam, and Windows games run where SELinux would block them.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0064] **Item: virtual machines.**
  From the owner's machine: QEMU/KVM. Offered where the processor
  supports virtualisation. Pick the openSUSE pattern and a graphical
  manager when built.
  Shipped 2026-10-12: VirtualMachinesItem, after the gaming additions.
  Offered where a flags line in /proc/cpuinfo lists vmx or svm as a
  whole word; otherwise "not needed here". Installs openSUSE's kvm_tools
  pattern (main repository), which requires kvm_server, libvirt and
  virt-manager. Done when virt-manager and libvirt-daemon-qemu are
  installed. openSUSE's systemd presets enable virtqemud.service and
  libvirt's sockets on install, so the sentence says it is ready after a
  restart. Not run here: an install, and whether virt-manager then asks
  for a password for qemu:///system. tst_virtualmachinesitem.
  **Layman:** Lets the computer run other operating systems in a window.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items.

- ✅ [GRND-0069] **Use on/off switches instead of tick boxes in every row.**
  The user prefers switches to tick boxes (2026-10-10). Qt has no switch
  widget, so ItemRow gets a small painted one: it keeps the item's
  title as its label, works from the keyboard, grows with the font
  (as the enlarged tick box does now, itemrow.cpp), follows the
  colour theme, and reports itself to screen readers as a checkable
  control. Applies to every row, the 0.6.0 lists of choices included (0.4.0 until 2026-10-16).
  Shipped 2026-10-10: src/gui/switch.* paints a QCheckBox as a switch,
  so keyboard and screen-reader behaviour are a tick box's. Test
  eachRowIsAnOnOffSwitch (tst_wizard) proven red on the tick box, then
  green. Every theme, the disabled state and right-to-left were checked
  by eye in an offscreen render.
  **Layman:** Each choice is an on/off switch, like a light switch, instead of a tick box.
  Kind: ux.
  Source: user-request-2026-10-10.
  Lanes: gui.

- ✅ [GRND-0070] **Trailer footage for the website, after 0.3.0 is published.**
  The website session asked for 3 to 6 demoreel clips plus notes.md
  (hook lines, tagline, captions, feature lines, platforms, sound).
  Brief: ~/.local/share/claude-handoff/ants-projects-hub-website-trailers-2026-10-10.md
  (shared; do not delete). Deliver to /mnt/Games/Trailers/incoming/groundwork/,
  then message ants-projects-hub-website. Deferred until 0.3.0 is out
  because it replaces tick boxes with switches; told the website session so.
  Released features only, demo data only (check mode prints the hostname).
  Resolved (2026-10-13): five clips and notes.md delivered to
  /mnt/Games/Trailers/incoming/groundwork/, recorded from the 0.3.0
  build; ants-projects-hub-website told. The Configuration page, which
  shows the hostname, is cut from every clip.
  **Layman:** A short video of Groundwork for its web page, recorded once the switches ship.
  Kind: marketing.
  Source: peer-request-2026-10-10 ants-projects-hub-website.

- ✅ [GRND-0071] **Packman: the full repository, with the system switched to its builds.**
  The user ruled on 2026-10-12 that a repository rule applies to
  everything: where software is in another repository, use it. ADR-0004
  supersedes ADR-0003 (Essentials only). The codecs item adds the full
  Packman repository and switches the system to Packman's builds, as
  opi 5.16.0 does (zypper dup --from packman --allow-downgrade
  --allow-vendor-change). Unblocks GRND-0062.
  Shipped 2026-10-12: packmanAlias now counts only a full Packman
  repository; packmanSteps adds it (alias packman, priority 90) where
  none is configured, leaving Essentials in place. The codecs item adds
  opi's dup step (zypper -n dup --from <alias> --allow-downgrade
  --allow-vendor-change) before installing the codecs, and reads "not
  done" on an Essentials-only system. Broadcom on Leap installs from the
  full repository too. Not run here: the dup on a fresh system.
  **Layman:** Groundwork uses Packman's full software source, so programs and drivers it offers are not held back.
  Kind: feature.
  Source: user-request-2026-10-12.
  Lanes: items.

- ✅ [GRND-0074] **Item: OneUp, offered beside the built-in updates.**
  From the user, 2026-10-12: offer the owner's OneUp
  (/mnt/Games/Scripts/Linux/OneUp) as an option for updates. It sits
  beside openSUSE's own updates and never replaces them: removing those
  would break things. OneUp installs from the home:milnet OBS repository
  (OneUp README, Install & run), as Ants Terminal does; copy
  AntsTerminalItem.
  Shipped 2026-10-12: OneUpItem, Nice to have, after Ants Terminal.
  Offered on Tumbleweed and Leap 16.0; home:milnet answers 404 for
  Slowroll and Leap 16.1 (checked 2026-10-12), and its package list holds
  oneup on both built systems. Adds the repository as home_milnet, the
  alias the README's .repo file gives, unless a repository at
  home:/milnet/ is already there; then refreshes and installs oneup.
  Touches nothing of openSUSE's own updates. Not run here: an install.
  tst_oneupitem.
  **Layman:** Offers OneUp, which updates everything on the computer with one click.
  Kind: feature.
  Source: user-request-2026-10-12.
  Lanes: items.

- ✅ [GRND-0075] **Keep the window on screen on Wayland, so Back, Next and Apply can be clicked.**
  Found in the fresh-Tumbleweed VM check before 0.3.0 (snapshot
  20261011, KDE on Wayland, 1280x1024). From the System setup page on,
  the window runs past the screen's bottom edge and its buttons cannot
  be clicked; only Alt+N and Enter reach them. Reproduced without
  touching the window.
  Cause: Wizard::fitRows (src/gui/wizard.cpp) grows the window, then
  calls move() to pull it up. Wayland lets no window move itself, so
  move() does nothing. Qt also reports no title bar height there, so the
  height cap can overshoot by a title bar.
  Planned fix: on Wayland, hide() and show() after growing so the
  desktop places the window afresh; leave room for a title bar when Qt
  reports none. Proof is the VM: buttons visible after the fix.
  The user ruled 2026-10-12: fix before releasing 0.3.0.
  VM check, rest of the run, all passed: system update; codecs (Packman
  added, dup ran clean, ffmpeg/vlc/Mesa/libheif from Packman, gst plays
  H.264, H.265, AAC, zypper verify clean); boot menu on systemd-boot
  (LoaderConfigTimeout EFI variable = 3); virtual machines; OneUp.
  AMD video not testable (no AMD GPU in the VM). Note, not a defect:
  the codecs install names gstreamer-plugins-bad/ugly/libav with --from
  packman; Packman lacks those names, so zypper took openSUSE's, which
  play everything on Packman's libavcodec.
  Resolved 2026-10-13: fitRows hides and re-shows the window on Wayland
  after growing it, and leaves room for a title bar Qt cannot see.
  Re-checked in the same VM: Essentials, System setup and
  Configuration each show the whole window, and a mouse click on Next
  works.
  **Layman:** On a fresh install the wizard's window grew past the bottom of the screen, hiding its buttons.
  Kind: fix.
  Source: vm-release-check-2026-10-12.
  Lanes: gui.

## 0.4.0 — A drive ready for openSUSE

User decision (2026-10-16): ship what is done on main as 0.4.0.

These items were built for later versions and moved here; the unbuilt

ones went to 0.5.0 and 0.6.0, renumbered to match.

- ✅ [GRND-0077] **First page offers three jobs.**
  Serves S5 and S6 (design.md, The shape in one paragraph). Set up this
  machine, carry this setup over, prepare a drive. On a live system only
  preparing is offered: detect a live system. Measure first, in a VM,
  whether the AppImage starts on openSUSE's live images (it needs FUSE 2,
  which a live image may lack); if it does not, say how the prepare job
  reaches a live system. No spec: one subsystem, cheap to redo.
  Done (2026-10-15). Measured in a VM: the 0.3.1 AppImage starts on
  Tumbleweed's XFCE live image and its Rescue CD. Both carry fuse3 and
  libfuse2, and the AppImage's runtime needs neither library. Leap 16
  publishes no live image. A live system is told by rd.live.image in
  /proc/cmdline (isLiveSystem). The first page offers the jobs that are
  built, as a choice once there are two; a live system is offered only
  preparing a drive, and until that is built the page says there is
  nothing to do. GRND-0076 and GRND-0078 each add their job to
  WizardSetup::jobs.
  **Layman:** Groundwork's first page lets you choose: set up this machine, carry its setup to a new install, or prepare a drive.
  Kind: feature.
  Source: user-request-2026-10-15.
  Lanes: wizard, core.

- ✅ [GRND-0076] **Prepare a drive for installing openSUSE.**
  User request (2026-10-15): a second job beside first-run setup. The
  two work alone; when both are used, the first informs the second.
  Answers given the same day:
  - Runs from a live USB stick and on a working Linux machine
    preparing another drive.
  - Gathers what the machine has (graphics, Wi-Fi and the like) and the
    user's choices into a saved file; setup reads it after the install
    and sets the switches.
  - Suggests partition layouts; the user may build a custom one instead.
  - Where Windows is on the drive, advise before anything shrinks:
    back up, turn off Fast Startup, check for BitLocker, shrink from
    Windows' own Disk Management. Defragmenting is optional, for spinning
    disks (the user asked for it; it eases shrinking, it protects nothing).
  - The openSUSE installer stays a full alternative; preparing is
    optional.
  Changes scope: brief.md and discovery.md both say "Not an installer".
  Update those first, then design it with write-spec (wiping a drive
  cannot be undone).
  Widened (2026-10-15, user): on an installed machine, Groundwork
  gathers that machine's setup, asks which parts to keep for the next
  install, and saves them. After the install, setup starts from that
  file, plus Groundwork's usual items. Parts carried: Groundwork's own
  items, programs the user added, extra software sources, and desktop
  and app settings (lifts "no dotfile management"). Discovery amended
  and agreed the same day: S5 (prepare a drive), S6 (carry a setup
  over), and "Not a backup tool". Next: write-spec.
  Split (2026-10-15): design.md amended and agreed by the user. This
  item is now preparing a drive only (design.md, Preparing a drive; S5).
  The three-job first page is GRND-0077, gathering and saving a setup
  GRND-0078, starting from a saved setup GRND-0079. Wiping is confirmed
  with a switch (user, 2026-10-15). Needs a spec first (write-spec).
  Spec accepted (2026-10-15): docs/specs/GRND-0076-prepare-a-drive.md.
  User rulings the same day: beside Windows, a new start-up partition;
  room to hibernate on every layout, starting on when memory-sized swap
  is at most 5 % of the space, with the share stated otherwise.
  Progress (2026-10-15): stage 1 of 4 committed (eb716bc, not pushed):
  src/drives/ and tst_drives, 31 passing; scripts checked with real
  sfdisk on image files. Stage 2 written but UNCOMMITTED:
  Worker::prepareDrive and --worker --prepare-drive FILE (worker.cpp/.h,
  main.cpp, CMakeLists.txt), plus partitionSizes and addedPartitions in
  drives. It builds; it has no tests yet; tst_translations fails until
  update_translations runs and the new gw::Drives / gw::Worker strings
  get translations (it also reports a context named "gw", not yet
  diagnosed). Next: tst_worker cases for INV-3, INV-4, INV-6 with fake
  lsblk, sfdisk, udevadm and mkfs.*; then stage 3, the wizard's prepare
  pages (INV-2) and Job::PrepareDrive in main.cpp's jobs; then stage 4,
  a VM run. Live images and 64 GiB / 100 GiB test images are in
  /mnt/Emulators/claude-scratch/grnd-live; the QMP helper is
  /mnt/Emulators/claude-scratch/grnd-vm/qmp.py.
  Progress (2026-10-15, later): stage 2 committed. tst_worker covers
  INV-3, INV-4 and INV-6 with fake lsblk, sfdisk, udevadm and mkfs.*,
  plus a whole-drive run that ends ok; each guard was broken in turn and
  its test went red. The "gw" context was Drives' free functions calling
  a local tr(), which lupdate filed under "gw"; each call now names
  gw::Drives. New strings drafted in all 14 languages.
  worker-interface.md names --prepare-drive. Next: stage 3, the wizard's
  prepare pages (INV-2: Apply needs the "I understand" switch) and
  Job::PrepareDrive in main.cpp's jobs; then stage 4, a VM run.
  Progress (2026-10-16): stage 3 committed and pushed (42fa72a). The
  first page offers preparing a drive; its pages are the drive, Windows'
  checklist, the layout (suggestions or custom, with the
  room-to-hibernate switch) and confirm, whose Apply waits for "I
  understand" (INV-2). The Worker prints what to set in the installer
  per new partition (spec 4.6). Five tst_wizard cases and one tst_worker
  check, each seen red; gate 45 of 45. 52 new strings drafted in all 14
  languages, not yet looked at right to left. Next: stage 4, a VM run on
  a blank virtual disk (whole drive with separate home), then NTFS plus
  free space (beside), each followed by the installer.
  Stage 4, run 1 (2026-10-16): passed after fixes. Live Tumbleweed
  XFCE (20261013) in QEMU, UEFI, blank 100 GiB disk; whole drive with
  separate home and room to hibernate. Groundwork wrote start-up 4 GiB,
  swap 4 GiB, system 52.5 GiB, home 39.5 GiB, as the page said. The
  YaST NET installer (20261014), Expert Partitioner from existing
  partitions, set as the run page said: it installed and booted;
  systemd-boot on the start-up partition, snapper's first snapshot,
  swap on, home XFS at /home. Three faults found and fixed (b135b11):
  the prepare pages squeezed their text at the window's first size;
  the installer leaves snapshots off unless the hint asks; formatting
  the start-up partition there made it a Windows data partition and
  the boot menu could not be written, so the hint now says not to.
  Stage 4, run 2 (2026-10-16): passed. A 100 GiB GPT disk holding a
  Windows layout (start-up 100 MiB, reserved 16 MiB, NTFS 40 GiB,
  recovery 10 GiB at the end) with about 50 GiB free between them;
  beside Windows, in Arabic. Groundwork added start-up 4 GiB, swap
  2 GiB and system 43.9 GiB in the free space; the Windows partitions
  kept their starts and sizes, and the NTFS volume its serial. The
  YaST installer, set as the hints said, installed and booted with
  systemd-boot on the new start-up partition; afterwards Windows'
  start-up partition and the NTFS partition's first 256 MiB hashed the
  same as before the install. Right to left: the drive lines and the
  hints scrambled paths ("dev/vda3/"); fixed (0358218) and seen fixed
  in Arabic. Hebrew was not viewed. Open: on a drive with Windows the
  layout page starts on "the whole drive", which erases Windows.
  Done (2026-10-16): stages 1 to 4 committed; both VM runs of spec § 7
  passed, after the fixes in b135b11 and 0358218.
  Resolved (2026-10-16, the user's ruling): a drive with Windows now
  starts on "beside Windows" where it fits (93a8a50). Also fixed after
  the runs: the run page crashed when closed with the Worker's output
  unread (a069ac9).
  **Layman:** Groundwork can get a new drive ready before openSUSE is installed, and remember what it found to make setup afterwards smoother.
  Kind: feature.
  Source: user-request-2026-10-15.
  Lanes: core, wizard, packaging.
  Blocked-by: GRND-0077.

- ✅ [GRND-0081] **Items: developer tools for Claude Code (ripgrep, git), and tree-sitter.**
  User request (2026-10-16): offer developer tools, including the code
  tracer whose name was "tree something", as a step a non-developer can
  skip. It joins GRND-0027's developer tools group on the Nice to have
  page, where each item is its own switch and starts off unless chosen.
  Packages on Tumbleweed (zypper search, 2026-10-16): tree-sitter (the
  command), libtree-sitter0_27, and one tree-sitter-<language> package
  per language (tree-sitter-c, -cpp, -python, -bash, -rust, -lua, -json
  among them). Before building: pick the language set; check each
  package exists on Leap 16 and Slowroll, and leave out what does not.
  Widened (user, 2026-10-16): Ants Terminal, and through it Claude
  Code, will use tree-sitter, so it needs installing; the item also
  installs any other tool that helps Claude Code, in particular by
  cutting its token use. This conflicts with claude-config's message the
  same day (ANTS-5734 to vendor its grammars, no system packages); asked
  ants-terminal the same day for the packages it needs or prefers, which
  languages, and which are required. Build from its answer.
  ants-terminal's answer (2026-10-16): Ants Terminal uses tree-sitter
  compiled into ants-mcpd (ANTS-5734 spec, its INV-17 tests that the
  system library is NOT linked), so users need no tree-sitter packages;
  they help only someone developing Ants Terminal. Effectively required
  for Claude Code with Ants: ripgrep (workspace_search and cited_by refuse
  without it) and git. Helpful, used where present: the audit lints
  mypy, cppcheck, clang-tidy, ShellCheck; jq and gh. No verb calls fd,
  universal-ctags or clangd. Tumbleweed names checked with zypper search
  the same day: ripgrep, git, clang-tools, cppcheck, ShellCheck, jq, gh,
  and python313-mypy (python3-mypy does not exist); ruff and semgrep are
  not in openSUSE's main repository. Open for the user: keep tree-sitter
  in the switch or not.
  User decisions (2026-10-16): 0.5.0, after GRND-0076. Keep
  tree-sitter, as its own switch, since a user may not use Ants Terminal.
  When Ants Terminal is switched on, tree-sitter switches off (if it was
  on) with a note saying Ants Terminal includes it. The core switch is
  ripgrep and git, with the checked extras. Building it needs a new rule
  in Selection: switching one item on switches another off, with a
  reason, alongside today's needs-and-pulls.
  Built 2026-10-16 (1c08316). Switches "Tools for Claude Code"
  (ripgrep, git, clang-tools, cppcheck, ShellCheck, jq, gh,
  python313-mypy) and "tree-sitter" (the command, with C, C++, Python,
  bash, Rust, Lua and JSON grammars). Every name found with zypper
  search on Tumbleweed, Leap 16.0 and Slowroll the same day. New Core
  rule: an item includes another; switching Ants Terminal on switches
  tree-sitter off, and its row says so. Gate: 45 of 45 ctest.
  User decision (2026-10-16): tree-sitter also installs the GLSL,
  QML, Make, Meson, YAML, TOML, XML, Markdown, JavaScript, TypeScript,
  HTML, CSS, Go, Java, C#, Ruby and PHP grammars.
  **Layman:** A switch among the developer tools that installs what Claude Code and Ants Terminal use to read code, so they work better and cheaper; anyone who is not a developer leaves it off.
  Kind: feature.
  Source: user-request-2026-10-16.
  Lanes: items.

- ✅ [GRND-0084] **Prepare a drive: no silent fall-back to erasing Windows.**
  LayoutPage::rebuildChoices (src/gui/preparepages.cpp): when the chosen
  suggestion stops fitting, as when "room to hibernate" grows swap past
  the free space beside Windows, it falls back to offered.first(), the
  whole drive, which erases Windows. The "I understand" switch still
  guards it. Offered to the user 2026-10-16, not yet decided: on a drive
  with Windows, choose nothing then, so the user must pick. Follows the
  user's ruling that a Windows drive starts beside it (93a8a50).
  User decision (2026-10-16): on a drive with Windows, choose nothing
  when the chosen suggestion stops fitting, so the user must pick.
  Built 2026-10-16 (8c62f1e): on a drive with Windows, the layout page
  chooses nothing when the chosen suggestion stops fitting; Next stays
  off until the user picks.
  **Layman:** If a bigger swap no longer fits beside Windows, the layout page should ask again rather than pick erasing the whole drive.
  Kind: ux.
  Source: in-session-2026-10-16.
  Lanes: wizard.

## 0.5.0 — Ready for the next install

Preparing a drive and carrying a setup over (discovery S5, S6; design.md,
Preparing a drive and Carrying a setup over). Split from GRND-0076 on
2026-10-15.

- ✅ [GRND-0078] **Gather a setup and save it to a file.**
  Serves S6 (design.md, Carrying a setup over). Gathers Groundwork's done
  items, programs zypper marks as asked for (i+), Flatpak apps, added
  software sources, and desktop and app settings app by app. Settings
  holding secrets start switched off and warn when switched on (user
  ruling 2026-10-15). Needs a spec first (write-spec): the saved file's
  format is a contract between two jobs and two installs.
  Spec accepted (2026-10-15): docs/specs/GRND-0078-saved-setup-file.md.
  Claude's calls there, open to the user: an uncompressed tar file,
  .local/share mostly left out, settings over 100 MiB start off.
  User decision (2026-10-16): all three of Claude's calls accepted —
  an uncompressed tar file, ~/.local/share left out except § 4.4's
  settings folders, and a settings row over 100 MiB starts off.
  Built 2026-10-19 in bd12241: src/carry/, the wizard's carry pages, and
  the Worker's --save-setup. Gate 46 of 46. Not yet run on a real
  machine or a vfat stick (spec § 7's manual check, before release).
  Manual check passed 2026-10-26. The user's real setup was saved
  from this machine to a 16 GB FAT32 stick (a vfat image attached as a
  loop device). The save page chose the stick by itself and read it as
  a vfat drive. tar -tvf lists the file, manifest first, and no .partial
  was left. Manifest: 27 items, 340 packages, 17 Flatpaks, 7 sources,
  147 settings.
  **Layman:** Groundwork can list what is set up on this machine, let you keep or drop each part, and save it for your next install.
  Kind: feature.
  Source: user-request-2026-10-15.
  Lanes: carry, wizard.
  Blocked-by: GRND-0077.

- ✅ [GRND-0079] **Start a new install from a saved setup.**
  Serves S6 (design.md, Carrying a setup over). The setup job's first
  page offers a saved file; kept items start switched on; programs and
  sources become items, sources first; settings are copied as the user
  after the programs, keeping any file they replace. Where the file holds
  secrets, the last page warns again and offers to remove them or delete
  the file, only on the user's say-so. Built under the saved file's spec
  from the item that gathers a setup.
  Built 2026-10-20 (36c3fcc), unreleased, under
  docs/specs/GRND-0079-start-from-saved-setup.md. A failed software
  source is never added; Flatpak sources other than Flathub are named
  for the user to add, not restored (user, 2026-10-20). Still due before
  0.5.0: the spec's manual check, a real file on a vfat stick restored
  in a fresh Tumbleweed VM, and a look at the new page on screen.
  Manual check 2026-10-26, partly passed. That file, on the stick as a
  USB drive, restored in a fresh Tumbleweed VM (Minimal-VM image of
  Snapshot20261024, plus the KDE pattern). The file dialog opened on the
  stick, filtered to saved setups. The saved-setup page showed the file
  and date, and marked the AMD item as not needed here. All 27 items,
  the sources, the 17 Flatpaks and the settings came back. Programs
  from your saved file failed: GRND-0086. Still to do: the saved-setup
  page in Arabic and Hebrew (the VM needed noto-sans-arabic-fonts and
  noto-sans-hebrew-fonts; installed, not yet looked at).
  Correction (2026-10-29): the 2026-10-26 note that the 17 Flatpaks came
  back is wrong. That run's log names nine as "Not found on this
  system": the four from the user's own sources, by design, and five
  Flathub apps installed per user (GRND-0088). Re-run 2026-10-29 with
  GRND-0086's fix: all four items ended ok; 331 of the 340 saved
  programs are installed, the rest unknown to this system's sources or
  left to the installer.
  Arabic and Hebrew look, 2026-10-29: the saved-setup page lays out right
  to left; file name, source addresses, package names and settings paths
  keep their direction. One fault, the date ("Oct 2026 05:46:39 26"),
  fixed in 55f2010; not yet seen in a VM build. Qt's own file dialog
  keeps English buttons there.
  **Layman:** After reinstalling, Groundwork can read your saved file and switch on everything you kept.
  Kind: feature.
  Source: user-request-2026-10-15.
  Lanes: carry, wizard, worker.
  Blocked-by: GRND-0078.

- ✅ [GRND-0082] **Item: Claude Code.**
  User request (2026-10-16): offer to install Claude Code. Ants Terminal
  will offer it in its own first-run wizard; Groundwork offers it too,
  for users who do not use Ants Terminal. Joins GRND-0027's developer
  tools group.
  Official methods (code.claude.com/docs/en/setup, read 2026-10-16):
  the native installer, curl -fsSL https://claude.ai/install.sh | bash,
  per user, no root, into ~/.local/bin and ~/.local/share/claude,
  updating itself; or a signed RPM repository for Fedora and RHEL,
  https://downloads.claude.ai/claude-code/rpm/stable, package
  claude-code, updated by the package manager. openSUSE is not named;
  listed systems are Ubuntu 20.04+, Debian 10+, Alpine 3.19+; 4 GB RAM,
  x64 or ARM64. Needs a paid plan to use.
  To settle before building: the method (the RPM repository through
  zypper fits Groundwork's no-shell rule and its updates; the native
  installer runs a downloaded script), and whether the RPM installs on
  Tumbleweed, Leap 16 and Slowroll (a VM check). Check: already done
  when claude is on PATH. With Ants Terminal switched on, say that Ants
  Terminal offers it too.
  User decisions (2026-10-16): 0.5.0, beside GRND-0081. Install from
  Anthropic's signed RPM repository through zypper. First a VM check
  that it installs on Tumbleweed, Leap 16 and Slowroll; where it does
  not, fall back to the native installer there.
  Install check (2026-10-26, podman containers in place of VMs, user
  choice that day): claude-code 2.1.308 installs through zypper from the
  stable repository on Tumbleweed, Leap 16.0 and Slowroll (a Tumbleweed
  container switched to the Slowroll oss repository with zypper dup;
  there is no Slowroll image). Steps that worked on all three: fetch
  https://downloads.claude.ai/keys/claude-code.asc, check its fingerprint
  is 31DDDE24DDFAB679F42D7BD2BAA929FF1A7ECACE, rpm --import it, zypper
  addrepo --refresh the stable URL, zypper -n install claude-code. No
  --gpg-auto-import-keys needed. claude lands at /usr/bin/claude. The
  package requires only glibc >= 2.17. So no native-installer fallback is
  needed on any of the three.
  Built 2026-10-26 (b86a46a), unreleased. The key is built in and
  imported from /etc/pki/rpm-gpg/claude-code.asc; the steps ran in
  Tumbleweed and Leap 16.0 containers that day. The row says "Ants
  Terminal offers this too." while Ants Terminal is switched on.
  Ants Terminal confirmed (its session, 2026-10-26): ANTS-5744 (d79ed406)
  offers Claude Code in its welcome dialog through Anthropic's native
  installer, into ~/.local/bin, only when it finds none (claude on PATH,
  ~/.local/bin/claude, or ~/.claude). Built, not released: its newest
  tag, v0.7.114, lacks it. No double install: Groundwork's check also
  looks in ~/.local/bin, and Ants Terminal sees /usr/bin/claude. The row
  "Ants Terminal offers this too." is true only once that Ants Terminal
  release ships.
  2026-10-29 audit: the row no longer says "Ants Terminal offers this
  too" (3d2d019). Per the Ants Terminal session, no released Ants
  Terminal offers Claude Code yet: newest tag v0.7.114 (2026-10-12);
  ANTS-5744 lands in its next release, planned 0.8.0. Re-adding it is
  GRND-0096.
  **Layman:** A switch among the developer tools that installs Claude Code, Anthropic's coding assistant, for people who do not get it through Ants Terminal.
  Kind: feature.
  Source: user-request-2026-10-16.
  Lanes: items.

- ✅ [GRND-0085] **One unreadable file under a setting fails the whole save.**
  Found while building GRND-0078, not measured on a real home. The
  spec's tar --create (§ 4.5) exits 2 on a file it cannot read, so the
  run ends fail. Candidate: tar --ignore-failed-read, which turns it
  into a warning, plus a HINT naming the setting. That changes the
  spec's argument list, so it needs the user's say first.
  User decision (2026-10-26): skip the unreadable file, finish the
  save, and name the setting in a HINT. Build with
  tar --ignore-failed-read.
  Built 2026-10-26. tar runs with --ignore-failed-read; the Worker
  finds unreadable files under each setting itself, since tar's
  warnings come in the user's language, and one HINT names those
  settings. A setting that is one unreadable file still fails, as
  "The file is missing ...", since nothing of it can be saved.
  Test: tst_worker anUnreadableFileIsLeftOut.
  **Layman:** If one settings file cannot be read, such as a file left owned by root, saving the setup fails instead of skipping that file.
  Kind: fix.
  Source: claude-2026-10-19.
  Lanes: carry, worker.

- ✅ [GRND-0086] **One clashing package stops every carried program installing.**
  Found in GRND-0079's manual check (2026-10-26). The carried-packages
  step installs all saved packages in one zypper -n --ignore-unknown
  install. The saved list held kernel-default; the VM image has
  kernel-default-base, which conflicts. zypper -n answered its question
  with cancel, exit 4, and none of the 340 packages were installed.
  Unknown names (cursor, freedownloadmanager, ROCm libraries) were
  skipped as designed. The log is in the VM at
  ~/.local/state/groundwork/logs/run-20261026-062903.log, copied to
  /mnt/Emulators/claude-scratch/grnd-live/run79/restore-run.log.
  To settle with the user: (a) on a failed batch, install the rest and
  name the ones that could not go in; (b) leave out packages the
  installer chooses, such as kernels and boot loaders (kernel-default,
  shim, grub2-*, sdbootutil); or both. A full Tumbleweed install has
  kernel-default, so this exact clash is partly the VM's.
  User chose both (2026-10-29). Built 2026-10-29 in f31ba33: the
  installer's own choices (kernel flavours, boot loaders, the security
  framework pattern) are neither gathered nor read back; a failed batch
  (exit 4 or 8) is installed in halves until a name fails alone, which
  the run names. Specs GRND-0078 INV-11 and GRND-0079 INV-10. Gate 47 of
  47. Still due: re-run the restore in the VM.
  VM re-run 2026-10-29 (fresh AppImage of f31ba33, the 2026-10-26 file
  on the stick): the five installer-chosen names were left out and
  zypper took the rest in one go, where it had refused all before.
  The VM's 24 GB root then filled (GRND-0087); with the root grown to
  60 GB a second run ended all four items ok, 331 of 340 programs in.
  **Layman:** When one saved program cannot be installed on the new system, none of the others are installed either.
  Kind: fix.
  Source: grnd-0079-manual-check-2026-10-26.
  Lanes: carry, worker.

- ✅ [GRND-0088] **Flathub apps installed per user are not restored.**
  Found in GRND-0086's VM check (2026-10-29); the 2026-10-26 run's log
  shows the same, though GRND-0079's note recorded all 17 as back.
  Five saved apps from Flathub had "installation": "user". Each step
  ran flatpak install --user flathub APP and failed with "No remote refs
  found for 'flathub'": the flathub item adds Flathub system-wide only.
  The run named them "Not installed". Fix to settle with the user: add
  Flathub to the user's own installation before a user app, or install
  those apps system-wide. Apps from sources other than Flathub stay
  named for the user to add (GRND-0079 spec, user 2026-10-20).
  User decision (2026-10-29): the person restoring chooses, per app.
  Each Flathub app saved with "installation": "user" gets its own choice
  on the saved-setup page: just for you (as saved) or for everyone on
  this computer. Just for you adds Flathub to the user's own
  installation first (flatpak remote-add --user --if-not-exists), no
  password. Needs GRND-0079 spec § 4.4 and § 4.6 (the choices file)
  amended before building. A first test written for a system-wide-only
  fix was set aside: /mnt/Emulators/claude-scratch/gw88-systemwide-test.patch.
  Spec amended 2026-10-29:
  docs/specs/GRND-0079-start-from-saved-setup.md § 4.2, § 4.6, INV-11. A
  container run the same day measured flatpak remote-add --user
  --if-not-exists flathub as exit 0, twice, with no password.
  Built 2026-10-29 (585c875), tests green with fakes. Still owed: the VM
  check, a real per-user Flathub app restored both ways.
  VM check passed 2026-10-29, AppImage from 786ce65, fresh Tumbleweed
  (Minimal-VM 20261024 + Plasma), saved on the host. Run 1, all as
  saved: PeaZip, VICE, Discord and steam-rom-manager came back in the
  user's installation; flathub was added there (flatpak remotes: flathub
  system, flathub user). Run 2, a fresh copy, PeaZip and VICE switched
  to "For everyone": both installed system-wide, nothing per user, no
  user remote added. The switch showed only under the five Flathub apps
  saved per user, off. Findings filed as GRND-0100 to GRND-0102.
  **Layman:** Flatpak apps you had installed just for yourself, rather than for the whole computer, do not come back from a saved file.
  Kind: fix.
  Source: grnd-0086-vm-check-2026-10-29.
  Lanes: carry, worker.

## 0.6.0 — Your own set-up

Items that need the user's own choices in the window (decided 2026-10-10). Each
has a written design before it is built.

Numbered 0.4.0 until 2026-10-16, when the user chose to ship what was
built as 0.4.0 instead.

- ✅ [GRND-0065] **Your GitHub projects, copied into a folder you choose.**
  The user liked this over a personal list (2026-10-10): sign in
  once, list the user's repositories, tick which to copy, choose the
  folder. Private ones work once signed in. Copying runs as the user,
  not root. Needs a design first: signing in from a window, a list of
  choices rather than one switch, and nothing personal in the source.
  Next, with GRND-0073, after the user's reinstall (user, 2026-10-30).
  Spec: docs/specs/GRND-0065-copy-github-projects.md, accepted
  2026-10-30. A job of its own rather than a row, with forks starting
  off (user, 2026-10-30).
  Built 2026-10-30 against spec; serves S7. Tests use a fake gh. Still
  to run: the spec's section 7 VM recipe, which needs the user's GitHub
  sign-in in a browser on the VM (INV-10), and Leap's step 7. Leap 16.0
  metadata lists gh and git (read 2026-10-30).
  New text still to translate, in one pass with GRND-0073's. The VM
  recipe needs the user to sign in to GitHub in the VM's browser, so it
  waits for them; a session cannot do it alone.
  Decided (user, 2026-11-04): run the section 7 recipe now in a
  throwaway VM, the user typing the sign-in code shown. 0.6.0 is cut
  once it passes.
  Translations done 2026-11-04.
  Section 7 recipe passed 2026-11-04 on Tumbleweed (steps 1-6, the user
  signing in) and Leap 16.0 (step 7: the Worker installed git and gh;
  gh printed a code in the shape oneTimeCode reads). Step 5 broke the
  VM's saved token instead of revoking on GitHub: revoking the GitHub
  CLI app would also sign out the host's gh. A bad token after the list
  loaded made the copy fail with no password box and no partial folder.
  Polish found on the way is GRND-0115.
  **Layman:** Sign in to GitHub once, tick your projects, and Groundwork copies them onto the new computer.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items, gui.

- ✅ [GRND-0066] **Item: share folders on the network.**
  From the owner's machine: Samba (smb and nmb) with wsdd so Windows
  finds it, and the firewall opened for it. Needs a design first: which
  folders, who may open them, and a Samba password.
  The user's design choices, 2026-10-30. Who opens: anyone at home, no
  password (Claude recommended a password; the user chose otherwise).
  Changes: set per share, some look-only and others letting people add
  files. Folders: picked in Groundwork, with an add-folder list. A spec
  is owed under spec-format.md section 1: this is a security boundary
  with real design choices. Not started.
  Seen on the owner's machine the same day: wsdd is installed but off,
  so the item must decide whether to switch it on. `--set id=value`
  (Wizard::workerArguments) is the existing path for a typed value.
  Built 2026-10-30 from docs/specs/GRND-0066-network-shares.md. Unit
  tests pass. Its spec's manual VM recipe (INV-13) is what proves Samba
  obeys the file, and it stays owed until run. Leap 16.0 offers wsdd 0.8
  with its firewalld service, read from that release's repo/oss
  metadata. Translations are unfinished in every .ts file.
  Shipped 2026-10-30. The spec's recipe ran in a Tumbleweed VM with
  SELinux enforcing and firewalld on: a guest reads a look-only share
  and cannot write to it, adds a file to the other and it belongs to the
  user, cannot follow a link to /etc/passwd, and is refused by Samba's
  stock shares. Nothing yet shows whether Windows finds or opens the
  shares: no Windows machine was used.
  2026-12-23, from the spare Windows 10 PC (10.0.19045) over ssh: `net
  view \\192.168.0.214` listed this computer's shares and `dir` opened
  the guest share ROMS with no password. Those shares were made by hand
  with the same guest settings, not by Groundwork's file. The Windows
  client has insecure guest logons on and signing not required. Not yet
  seen: whether the computer appears under Network by itself, since wsdd
  is off on this computer.
  2026-12-23, spec §7 step 7 run from the Windows 10 PC: with wsdd
  started on this computer (and its firewalld services added for the
  session), a WS-Discovery probe got a ProbeMatch of type pub:Computer
  from 192.168.0.214, and Explorer's Network folder listed ANTSPC under
  Computer. With wsdd stopped again, ANTSPC was gone from the list. So
  wsdd is what lets Windows find the computer. Still untried: Windows 11
  24H2, which refuses unsigned guest connections by default (§6).
  **Layman:** Lets other computers at home open folders you choose on this one.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items, gui.

- ✅ [GRND-0067] **Item: mount extra drives at start-up.**
  From the owner's machine: fstab entries by UUID with nofail,
  noatime, nosuid, nodev and x-gvfs-show, so a missing drive never
  stops the boot. Needs a design first: which drives, where they
  appear, and never touching a drive in use.
  Design, user 2026-10-30: one row, no picker. It covers every
  internal partition with a data filesystem that fstab does not
  list, leaving out USB and removable drives, Windows (ntfs,
  BitLocker), swap, boot, encrypted and LVM or RAID members. Each
  mounts at /mnt/<label>, or a short UUID name without a label. An
  empty drive's top folder becomes the user's; a drive with files
  keeps its owner. A drive already open somewhere is not unmounted;
  its fstab line takes effect at the next start. No spec:
  spec-format.md section 1, one subsystem, choices settled here.
  Shipped 2026-10-30 in 9d14e4d.
  VM try, 2026-10-30, Tumbleweed: a blank ext4 drive labelled Extra was
  added to fstab and mounted at /mnt/Extra, the user could write to it,
  and it stayed mounted after a restart. With the drive removed, the
  computer still started.
  **Layman:** Second hard drives show up and are ready every time the computer starts.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items, gui.

- ✅ [GRND-0072] **Remember the chosen colour theme between runs.**
  The user ruled on 2026-10-12: yes. Their reason: Groundwork will hold
  more of the user's own settings over time. Design with write-spec
  first, beside the scan-and-restore item.
  Shipped 2026-10-30: saved in groundwork/settings.conf under the user's
  config folder; no spec, as design.md's Persistence line already
  allowed it.
  **Layman:** The wizard opens in the colour theme you picked last time.
  Kind: feature.
  Source: user-request-2026-10-12.
  Lanes: gui.

- ✅ [GRND-0073] **Scan a system's settings, and put them back after a reinstall.**
  From the user, 2026-10-12: Groundwork should scan the system for its
  configurations, so that after a reinstall it can reinstate them.
  Needs a write-spec design first: what is recorded, where the record
  lives so it survives a reinstall, and how restoring maps onto items.
  Scope, the user 2026-10-30: the carry job (GRND-0078, GRND-0079) now covers
  programs, sources, items and the user's own settings. This item adds
  system-wide settings outside the home folder, such as the firewall,
  printers and drive mounts. Item checks never run as root, so the design
  must say how root-only settings are read. Built after the user's reinstall.
  Spec: docs/specs/GRND-0073-system-settings.md, accepted 2026-10-30.
  Firewall, printers, drive mounts and network shares; Save asks for the
  password once, only for the firewall or printers (user, 2026-10-30).
  It amends GRND-0078 and GRND-0079.
  Built 2026-10-30 against spec, amended: Save keeps only the file names
  restore accepts, since firewalld writes .old copies beside its zones.
  Still to run: the spec's section 7 VM recipe (INV-11).
  VM recipe, 2026-10-30, Worker only over ssh: step 1 and the file half of
  step 2 done on one VM; the saved file held no .old file or cupsd.conf. The
  VM had password-free sudo and no window, so the password box half of step 2
  was not seen. Not yet run: steps 3 to 9, so spec section 15's questions are
  still open. Kit:
  /mnt/Emulators/claude-scratch/grnd-live/run73 (boot73.sh, vs,
  saved.tar, choices.json, vm/data.qcow2). New text still to translate.
  VM recipe, 2026-11-04, Worker only over ssh, Tumbleweed, SELinux
  enforcing: steps 3 to 8 pass (step 3's rows were not seen: no window).
  Spec §15 answered: restorecon is not needed and was dropped; reload
  takes the zones and the default zone. A share on the kept drive was
  listed but would not open, filed and fixed as GRND-0114. Still to run:
  step 9 on Leap 16, so this stays in progress. Translations done.
  Shipped 2026-11-04. Step 9 passed on Leap 16.0 the same day: the
  file saved on Tumbleweed restored firewall, printer, drive and share,
  with no SELinux denial. Not seen, for want of a window: step 2's
  password box at Save, and step 3's rows with printers marked secret.
  **Layman:** Groundwork notes how your computer is set up, so a fresh install can be set up the same way.
  Kind: feature.
  Source: user-request-2026-10-12.
  Lanes: items, core.

- ✅ [GRND-0114] **A shared folder on a newly formatted drive opens, not only lists.**
  Found 2026-11-04 in GRND-0073's VM recipe, Tumbleweed, SELinux
  enforcing. A share at /mnt/data/shared on an ext4 drive was listed by
  `smbclient -N -L` but `smbclient //host/shared` failed with
  NT_STATUS_BAD_NETWORK_NAME. smbd logged "canonicalize_connect_path
  failed", and an AVC showed smbd_t denied search on the drive's root,
  labelled unlabeled_t. The shared folder itself was samba_share_t;
  Samba's start script labels only the share path, not its parents. A
  drive formatted fresh, or under AppArmor before the SELinux switch,
  has an unlabelled root. `restorecon /mnt/data` set it to mnt_t, and
  the share then served note.txt.
  On a run from a saved file, network-shares ran before carried-mounts,
  so the drive was not yet mounted when Samba started.
  Fixed 2026-11-04. network-shares runs `restorecon --` on every parent
  of each shared folder before restarting Samba, where SELinux is on
  (GRND-0066 spec §4.6 step 4, INV-14). On a run from a saved file,
  carried-mounts now runs just before network-shares. Proven in a fresh
  Tumbleweed VM: a drive formatted ext4 there had an unlabelled root;
  after the item ran it was mnt_t and smbclient fetched a file from the
  share. The run-order half is proven by tst_carry only.
  **Layman:** A folder you share from a second drive can really be opened by other computers, even when the drive was formatted fresh or on a system without SELinux.
  Kind: fix.
  Source: vm-recipe-2026-11-04.
  Lanes: items.

- ✅ [GRND-0115] **GitHub job: plainer words on three pages.**
  Seen in the GRND-0065 VM check, 2026-11-04:
  - The tools page says "Next installs it" for git and gh together.
  - After sign-in, the projects page shows gh's raw lines: tick marks
    render as boxes, and "Failed to copy one-time code to clipboard"
    shows although Groundwork's own Copy button worked.
  - A copy that fails because the sign-in went bad says only "Copying
    the project failed (exit code 1)", not that signing in again fixes it.
  Shipped 2026-11-05 (f021e8a), translated into every language as
  drafts. Tests: tst_wizard twoMissingProgramsAreThem, tst_github
  signInWordsLeaveOutMarksAndTheClipboard and theSignInPageShowsTheCode,
  tst_worker aCopyFailingOnTheSignInSaysSo.
  **Layman:** The GitHub copying pages say things in plain words instead of showing gh's raw messages.
  Kind: ux.
  Source: grnd-0065-vm-check-2026-11-04.
  Lanes: gui.

## 0.7.0 — Fixes from the 2026-12-22 review

- ✅ [GRND-0124] **A tampered saved setup can make the computer run a program as administrator when connecting a drive.**
  Review type: Codebase. Severity: HIGH. From: V-001 (RC-01).
  src/carry/systemparts.cpp:167,178
  Read: any fstype of letters and dots passes; only fuse.sshfs of the
  fuse.* family is refused; strings of /usr/sbin/mount.fuse show /bin/sh
  -c; man mount documents subtype helpers. Spec GRND-0073 4.3 has the
  same gap.
  **Layman:** A doctored setup file could take control of the whole computer.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0125] **No test proves a saved file cannot bring control characters into a software source name or address.**
  Review type: Test. Severity: HIGH. From: V-002 (T-05).
  src/carry/carry.cpp:581 (baseurl via :121-125);
  tests/tst_carry.cpp:282,297-311
  Control-character case g.repo (:282) goes through gatherSources only
  (its own check, carry.cpp:323); the reader tests change gpgkey, alias
  (:594) and duplicate alias, never name or baseurl with a control
  character.
  **Layman:** Nothing checks that a doctored setup file cannot sneak hidden characters into where software is downloaded from.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0126] **Folders from a saved setup stay shared after you switch them off, go back, or drop the saved file.**
  Review type: Codebase. Severity: HIGH. From: V-003 (RC-05 = A1).
  src/gui/wizard.cpp:1055-1080, 984-1025
  switchOnKept returns once keptSwitched is set and only ever calls
  addFolder; clearSavedSetup removes no folder from the network-shares
  list (read).
  **Layman:** A folder you decided not to share could stay shared with others on your network.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0127] **The program path that hands the administrator password to sudo has no test.**
  Review type: Test. Severity: HIGH. From: V-004 (T-04).
  src/gui/askpassdialog.cpp:54-77; src/main.cpp:169-178
  grep -rn "runAskpass\|GROUNDWORK_ASKPASS" tests: only the socket
  variable name in tst_askpass.cpp:151; runAskpass is never called and
  no test starts the binary in askpass mode
  **Layman:** The part that handles your administrator password has never been automatically checked.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0128] **Saving printer/firewall settings can let another program running as you take over any system file.**
  Review type: Codebase. Severity: HIGH. From: V-005 (RC-02).
  src/worker/worker.cpp:498, :599-601
  Root tar writes, then root chowns, `system.tar` inside the user-owned
  state folder; nothing removes it first.
  **Layman:** Another program on your account could use a save step to overwrite important system files.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: worker.

- ✅ [GRND-0129] **The saved file is checked and then read again by an administrator step, so it can be swapped in between.**
  Review type: Codebase. Severity: MEDIUM. From: V-006 (RC-09).
  src/carry/carrieditems.cpp:344-365,449-462
  Read: systemMembers runs before the steps; root tar re-opens the same
  user-writable path after mkdir, and after a zypper install for
  printers
  **Layman:** The saved file could be switched for another one after it has been checked.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0130] **Restored printer and firewall files keep whatever permissions the saved file gives them.**
  Review type: Codebase. Severity: MEDIUM. From: V-007 (RC-10).
  src/carry/carrieditems.cpp:360-364,463-470
  Read: root tar has --no-same-owner but not --no-same-permissions; tar
  --help: preserve is the default for superuser; chmod only for
  printers.conf and classes.conf
  **Layman:** A saved file could leave printer or firewall settings open to the wrong people.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0131] **Backup copies of the Claude sign-in file start switched on with no warning.**
  Review type: Codebase. Severity: MEDIUM. From: V-008 (A4).
  src/carry/settingsgroups.cpp:42
  Read: entry match is exact unless the pattern ends in *; this machine
  has ~/.claude.json.bak* and .tmp* files (names only listed)
  **Layman:** Your Claude sign-in could be copied into a backup without you being told.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0132] **A share that was look-only can be restored as one anyone may change.**
  Review type: Codebase. Severity: MEDIUM. From: V-009 (RC-39, RD-38,
  lead systemparts.cpp:67-69).
  src/carry/systemparts.cpp:66-69
  Ran testparm on a scratch file: writable=yes then read only=yes is
  read-only (and read only=no then writable=no too); Groundwork ORs them
  into write=true
  **Layman:** A folder others could only read might become one they can change.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0133] **A shared folder limited to certain people can come back open to everyone.**
  Review type: Codebase. Severity: MEDIUM. From: V-010 (RC-08).
  src/carry/systemparts.cpp:56-72,218-227
  Read: only path, guest ok, read only, writable are parsed; valid
  users, hosts allow, available=no are ignored; restored via
  network-shares with no password. Spec 4.4 has the same gap
  **Layman:** A folder meant for certain people might end up open to anyone.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0134] **A link lets copied projects land in a hidden settings folder.**
  Review type: Codebase. Severity: MEDIUM. From: V-011 (RC-22;
  readability lead github.cpp:133-139; RD-03 (link-check divergence
  part)).
  src/github/github.cpp:119-148 (134);
  src/items/networksharesitem.cpp:174-175
  Probe: scratch HOME, home/work -> home/.ssh, real --worker
  --copy-github with fake gh: STEP_END ok, DONE 1/0, proj/ created
  inside .ssh. Sharing side re-tests canonicalFilePath(); copy side does
  not.
  **Layman:** Copied projects could end up somewhere hidden where settings live.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: github.

- ✅ [GRND-0135] **When your home folder is reached through a shortcut, its private keys can be shared by their real location.**
  Review type: Codebase. Severity: MEDIUM. From: V-012 (RC-16).
  src/items/networksharesitem.cpp:144
  Probe with HOME=a link: whyRefused returned empty for /data,
  /data/home/u and /data/home/u/.ssh; the linked spellings were refused
  **Layman:** Your private keys could end up shared on the network.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0136] **If the sharing settings file cannot be read, each run adds to it again and can take over one of your own shares and open it to guests.**
  Review type: Codebase. Severity: MEDIUM. From: V-013 (RC-20).
  src/items/networksharesitem.cpp:277 (and :235)
  Probe, mode-000 smb.conf: a [ROMS] share and another include line were
  planned; testparm on the merged result showed path replaced by the new
  folder and guest ok = Yes (valid users kept)
  **Layman:** One of your own shared folders could be opened to guests without you asking.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0137] **If a stand-in command cannot run, the tests would run the real sudo or package manager.**
  Review type: Test. Severity: MEDIUM. From: V-014 (T-06).
  tests/tst_worker.cpp:461 (header :1-3); tests/tst_github.cpp:134-142
  PATH is fakes then /usr/bin:/bin, though the header says the fakes are
  "alone on PATH"; nothing checks sudo/zypper resolve to the fakes, and
  QVERIFY inside writeFile only returns from the helper
  **Layman:** A faulty test setup could run real administrator commands on the computer running the tests.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0138] **Saved setup file (holds passwords, keys, printer settings) is readable by other accounts.**
  Review type: Codebase. Severity: MEDIUM. From: V-015 (RC-14).
  src/worker/worker.cpp:587-592, :638; src/carry/carry.cpp:695-701
  No permission is set anywhere (grep setPermissions/umask: only the
  state dir). Probe: tar-created file under umask 022 is 644; `mv` keeps
  it. Exposure depends on the folder chosen (this machine's home is
  700).
  **Layman:** Other people on this computer could read the passwords and keys in your saved setup.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: worker.

- ✅ [GRND-0139] **A tampered saved file can fill the disk with an oversized system file.**
  Review type: Codebase. Severity: LOW. From: V-016 (RC-41).
  src/carry/systemparts.cpp:120-159; src/carry/carrieditems.cpp:360
  Read: members are checked for name and type only; no size cap before
  root extract
  **Layman:** A doctored setup file could fill up the drive.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0140] **Names read from a saved file may end in a line break and still be accepted.**
  Review type: Codebase. Severity: LOW. From: V-017 (RC-42).
  src/carry/carry.cpp:105,111,117
  Read: patterns are ^...$ without DollarEndOnly, so $ matches before a
  final newline; alias then goes into a repo file and its file name
  **Layman:** The app accepts some slightly malformed names it should turn away.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0141] **Password box shows the incoming prompt as formatted text rather than plain text.**
  Review type: Codebase. Severity: LOW. From: V-019 (RC-28).
  src/gui/askpassdialog.cpp:32 (text from :25-31)
  `new QLabel(text, this)` with no setTextFormat, so Qt auto-detects
  rich text; runpage.cpp:29 sets PlainText for other Worker text.
  **Layman:** A crafted message could change how the password box looks.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0142] **Typed password is left in memory after use.**
  Review type: Codebase. Severity: LOW. From: V-020 (RC-29).
  src/gui/passwordchannel.cpp:127, :154;
  src/gui/askpassdialog.cpp:58-61, :73
  No wiping of any password buffer (grep explicit_bzero: none). Gain
  from fixing is limited: Qt's text field keeps its own copies.
  **Layman:** Your password stays in the computer's memory longer than needed.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0143] **A shortcut pointing somewhere that cannot be followed is accepted as a shared folder.**
  Review type: Codebase. Severity: LOW. From: V-021 (RC-49).
  src/items/networksharesitem.cpp:174-175
  Probe: links to /etc/gw-no-such and /root/x gave canonical path empty
  and no refusal
  **Layman:** The app may accept a shared folder it cannot actually check.
  Kind: security.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0144] **A restored drive can lose its old folder, so shares pointing there find nothing.**
  Review type: Codebase. Severity: HIGH. From: V-022 (RC-04 (3-verify
  "drives before sharing")).
  src/carry/carrieditems.cpp:606-617,554-567;
  src/items/catalogue.cpp:157
  [confirmed in part] Read: order is extra-drives, carried-mounts,
  network-shares; extra-drives writes UUID= at /mnt/<label> first, then
  carried-mounts sees the source taken and reads Done
  **Layman:** After a restore, shared folders on another drive may appear empty or missing.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0145] **Closing the window while the password is being asked leaves a hidden app stuck.**
  Review type: Codebase. Severity: HIGH. From: V-023 (RC-03, C1).
  src/gui/wizard.cpp:1130-1151; src/gui/runpage.cpp:97-113;
  src/gui/passwordchannel.cpp:153-154; src/worker/privilege.cpp…
  stopForClose only writes the stop file and hide()s; nothing refuses
  the pending request; askWindow read and sudo waitForFinished(-1) have
  no limit; app quits only on runFinished (wizard.cpp:654-657).
  **Layman:** Closing the window at the wrong moment leaves the app running unseen and stuck.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0146] **The delete question can name one saved file and delete another.**
  Review type: Codebase. Severity: HIGH. From: V-024 (RC-06).
  src/gui/wizard.cpp:374-385, 431-470
  cleanupPage hides secretsOffer only, never confirm or its text; "Yes"
  deletes m_saved->file, the newest one. Needs two saved files with
  secrets in one session, and the first question left unanswered or
  already used.
  **Layman:** You could end up deleting a different saved file from the one you were asked about.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0147] **Going back to the old saved-setup page after "Back to my choices" and flipping a switch crashes.**
  Review type: Codebase. Severity: HIGH. From: V-025 (RC-07).
  src/gui/wizard.cpp:700-707, 783-799
  back() stops at the first level page, so SavedSetupPage stays behind
  it with live rows (no re-init on Back); m_saved is null, row removed
  from m_rows, refreshRows does m_rows.value(cause)->title() on null
  (read, not …
  **Layman:** The app can close by itself when you go back and change a choice.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0148] **Pressing "Delete the file" or "Remove them" while the computer is being re-checked crashes.**
  Review type: Codebase. Severity: HIGH. From: V-026 (readability lead
  wizard.cpp:463).
  src/gui/wizard.cpp:406-412, 461-470
  backToChoices clears m_saved at once, the offer stays visible until
  the checks finish; erase/yes/remove dereference savedSetup()/m_saved
  (read, not run).
  **Layman:** The app can close by itself if you press a button while it is still checking.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0149] **The progress page does not scroll, so a long run grows past the screen.**
  Review type: Codebase. Severity: HIGH. From: V-027 (D1).
  src/gui/runpage.cpp:53-80, 120-134
  No QScrollArea in runpage.cpp; one label per step. Height figure
  (1171px, about 39 items) is verify-delivery's probe, not re-run.
  **Layman:** On a long run you cannot see everything because the page will not scroll.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0150] **The "Ready to apply" page does not scroll, so the list of changes can be cut off.**
  Review type: Codebase. Severity: HIGH. From: V-028 (D2).
  src/gui/wizard.cpp:296-313
  ReviewPage is a plain layout with one long label, no scroll area
  (read); 828px needed, 684 given is verify-delivery's probe.
  **Layman:** You may not be able to read the whole list of changes before agreeing to them.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0151] **A test that claims the sharing check runs no administrator or firewall command cannot fail.**
  Review type: Test. Severity: HIGH. From: V-089 (T-01).
  tests/tst_networksharesitem.cpp:295-309 (fake at :66-77)
  Only fake systemctl writes to the calls file; PATH is that one folder
  (:92) with no fake sudo or firewall-cmd, so the asserts at :308-309
  are true whatever the check runs
  **Layman:** A safety test would pass even if the thing it guards against happened.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0152] **The test for "service manager did not answer" would pass even without that handling.**
  Review type: Test. Severity: HIGH. From: V-090 (T-02).
  tests/tst_carrysystem.cpp:284-296 (fake tar :27-33)
  PATH is only the fakes (:289); fake tar ends in cat, which is not
  there, so member listing also gives CouldNotTell
  (carrieditems.cpp:342-348); only state is asserted, not the message.
  Read, not mutated
  **Layman:** A test meant to check a failure would pass even if the app ignored that failure.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0153] **No test proves a saved file is refused when a member climbs out of an allowed folder with.**
  Review type: Test. Severity: HIGH. From: V-091 (T-03).
  tests/tst_carry.cpp:497-515; src/carry/carry.cpp:680
  "../x" and the absolute member are also refused by the "not listed"
  check, so deleting carry.cpp:680 keeps them green; no test sends
  ".ssh/../x" (grep of tests). isSettingsPath itself is tested at :182.
  Read, not mutated
  **Layman:** Nothing checks that a doctored setup file cannot write outside its allowed folders.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0154] **The print service can restart itself while printers are being restored.**
  Review type: Codebase. Severity: MEDIUM. From: V-029 (RC-11).
  src/carry/carrieditems.cpp:458-460
  Ran: systemctl show cups.service gives TriggeredBy=cups.path
  cups.socket, both enabled here; only cups.service is stopped
  **Layman:** Restoring printers can be disturbed by the print service restarting on its own.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0155] **The same drive written two ways can be added to the start-up list twice.**
  Review type: Codebase. Severity: MEDIUM. From: V-030 (RC-12).
  src/carry/carrieditems.cpp:545-566
  Read: sources compared as text; LABEL=, UUID= and by-uuid path never
  match, so a different mount folder gets a second line
  **Layman:** A drive can be listed twice to connect at start-up.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0156] **Swapped drive folders are reported as already set up, with no note.**
  Review type: Codebase. Severity: MEDIUM. From: V-031 (RC-13 + lead
  carrieditems.cpp:559-560 (also RD-09 comment); RD-09).
  src/carry/carrieditems.cpp:559-560; src/carry/carrieditems.cpp:559-560
  Read: source and folder are tested in two separate lists, so they may
  match different lines + sources.contains && points.contains are
  independent, so they may come from two lines; then the drive lands in
  none of …
  **Layman:** The app says drive folders are already set up when they are the wrong way round.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0157] **Restoring apps installed just for you still asks for the password, and refusing stops everything.**
  Review type: Codebase. Severity: MEDIUM. From: V-032 (A2).
  src/carry/carrieditems.cpp:207,587-592; src/worker/worker.cpp:347-360
  Read: any flathub app adds the system-wide flathub item (which pulls
  system-update) even if all apps are user ones; a refused password
  returns AuthFailed for the whole run.
  2026-12-23: apps installed just for you no longer wait for the
  password (3661262). Open: a refused password still ends the whole run
  (worker.cpp Auth::Failed); carrying on with items that need no
  password is a decision for the user.
  User decision 2026-12-23: when the password is refused, carry on with
  the steps that need none, then list the ones skipped.
  2026-12-24: a refused password now skips only the items that need it
  (and their dependants), runs the rest, and lists the skipped ones at
  the end (26bf737). New wording waits for the translation pass.
  **Layman:** Restoring your own apps asks for a password it does not need, and saying no stops the whole restore.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0158] **One settings folder that is a shortcut stops all settings being restored.**
  Review type: Codebase. Severity: MEDIUM. From: V-033 (A3).
  src/carry/carrieditems.cpp:41-57,309-312
  Ran tar --diff with a symlinked folder: exit 2, "Cannot stat: Invalid
  cross-device link", not in the accepted list, so CouldNotTell and the
  item is skipped
  **Layman:** A single unusual folder stops all your settings coming back.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0159] **On computers set to keep new files private, settings the app writes cannot be read back, so lists and protections are lost.**
  Review type: Codebase. Severity: MEDIUM. From: V-034 (RC-21).
  src/core/item.h:68-79; src/items/networksharesitem.cpp:290
  dd and mkdir set no mode; man sudoers: umask_override is off by
  default so the umask is the union with the user's; no umask line in
  /usr/etc/sudoers or in the code
  **Layman:** On privacy-minded computers the app forgets its own lists and protections.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: core.

- ✅ [GRND-0160] **A project copy can stop for ever waiting for a password typed in a terminal.**
  Review type: Codebase. Severity: MEDIUM. From: V-035 (RC-23).
  src/github/github.cpp:218-224; src/worker/worker.cpp:86-129;
  src/gui/wizard.cpp:885-886
  Already signed in skips Sign in (so no --git-protocol https); clone
  env lacks BatchMode; runCommand has no timeout or new session; man
  ssh: passphrase is read from the current terminal if run from one.
  **Layman:** Copying projects can hang with no visible question to answer.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: github.

- ✅ [GRND-0161] **One old GitHub account with a dead sign-in blocks the whole job.**
  Review type: Codebase. Severity: MEDIUM. From: V-036 (RC-24).
  src/github/github.cpp:93; src/worker/worker.cpp:852
  gh 2.108.0 auth status --help: "If an account on any host ... has
  authentication issues, the command will exit with 1". No --hostname or
  --active is passed.
  **Layman:** One out-of-date GitHub sign-in stops everything else from being done.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: github.

- ✅ [GRND-0162] **A re-check after copying GitHub projects can wipe your choices or crash a saved setup loaded meanwhile.**
  Review type: Codebase. Severity: MEDIUM. From: V-037 (RC-25 +
  readability lead wizard.cpp:713).
  src/gui/wizard.cpp:709-745, 783-799
  startChecks runs with m_checksDone still true, so Next and loading a
  file are allowed; showResults then clears m_rows, results and
  selection, including carried rows; a later carried toggle reaches the
  null title at 799 …
  **Layman:** A background re-check can undo your choices or close the app.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0163] **Other buttons stay usable while passwords are being removed or the file deleted.**
  Review type: Codebase. Severity: MEDIUM. From: V-038 (RC-26 = C2 +
  readability lead wizard.cpp:458).
  src/gui/wizard.cpp:456-470; src/gui/runpage.cpp:118-148
  remove/yes call start() without hiding m_back or m_github; cleanupPage
  does not stop the process, and QProcess ignores a second start while
  busy.
  **Layman:** You can start other actions while passwords or files are still being removed.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0164] **Clicking the GitHub button during a re-check throws you back out of the GitHub pages.**
  Review type: Codebase. Severity: MEDIUM. From: V-039 (RC-27).
  src/gui/wizard.cpp:406-412, 700-716
  Back click disables only itself; the pending backToChoices callback
  calls back() until the first level page or one visited page, so it
  walks out of the GitHub job.
  **Layman:** You can be thrown out of the GitHub screens while using them.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0165] **The first page is squashed with large fonts on small screens.**
  Review type: Codebase. Severity: MEDIUM. From: V-040 (D3).
  src/gui/wizard.cpp:88-196
  WelcomePage has no scroll area; measurement is verify-delivery's
  probe.
  **Layman:** With large text on a small screen the first page is hard to read.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0166] **With large fonts the window can open taller than the screen.**
  Review type: Codebase. Severity: MEDIUM. From: V-041 (D4).
  src/gui/wizard.cpp:672-675
  resize takes qMax(sizeHint height, tall), so a tall sizeHint overrides
  the screen limit (read).
  **Layman:** With large text the window can be too tall to reach its buttons.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0167] **Settings readers for system services disagree, so a wake delay written with spaces or kept in /run is not noticed.**
  Review type: Debt. Severity: MEDIUM. From: V-042 (RD-04; Readability:
  wakeitem.cpp:40).
  src/items/wakeitem.cpp:35-53; logcapitem.cpp:26-49;
  hibernateitem.cpp:70-97; src/items/wakeitem.cpp:40
  (readability graded the duplication HIGH) Wake and log-cap match
  "Key=" only, hibernate trims around "="; wake reads 2 folders, others
  4.
  **Layman:** The app can miss a setting you have already made.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0168] **Drives that share one ID (two-disk btrfs, copied disks) get repeated start-up entries.**
  Review type: Codebase. Severity: MEDIUM. From: V-043 (RC-17).
  src/items/extradrivesitem.cpp:163-164 (and :88)
  Probe, three devices with one UUID: three fstab lines, two identical,
  and the same folder mounted twice
  **Layman:** Some drive setups collect repeated start-up entries.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0169] **If one drive fails to connect, the others are left unconnected but the item still shows as done.**
  Review type: Codebase. Severity: MEDIUM. From: V-044 (RC-18).
  src/items/extradrivesitem.cpp:202-218; src/worker/worker.cpp:347-355;
  extradrivesitem.cpp:181-182
  Probe step list writes all fstab lines before any mount; Worker breaks
  at the first failed step; check counts fstab entries only
  **Layman:** The app can report success while some drives are still not connected.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0170] **An empty new drive that is open on the desktop is never handed to you, so you cannot save files to it.**
  Review type: Codebase. Severity: MEDIUM. From: V-045 (RC-19).
  src/items/extradrivesitem.cpp:210-211
  Probe with a /run/media mount point: fstab line and daemon-reload
  only, no ownership step; the line then makes check read Done
  **Layman:** A new drive may stay unusable for saving your files.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0171] **Hand-edited software source files are misread (enabled=yes, spaces round =), and two readers disagree.**
  Review type: Debt. Severity: MEDIUM. From: V-046 (RD-26; Readability:
  packman.cpp:45).
  src/items/packman.cpp:42-45; carry/carry.cpp:238-253;
  src/items/packman.cpp:42-45
  packman.cpp accepts only "baseurl=" and "enabled=1"; parseRepoFile
  trims around "=" and takes 1/yes/true + Probe: enabled=yes treated as
  off; "enabled = 0" treated as on; "baseurl = ..." not found, so it
  would be added …
  **Layman:** The app can misread software sources you have edited by hand.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0172] **No test for Cancel in the in-page password field, a run ending while it waits, or a failed run leading on.**
  Review type: Codebase. Severity: MEDIUM. From: V-047 (T-21).
  tests/tst_askpass.cpp:146-171; tests/tst_wizard.cpp:1630-1670
  tst_askpass run-page test only types a password and presses Return;
  Cancel tests use the channel or standalone box; the two close-mid-run
  tests use a fake Worker that never asks a password. So no test covers
  RC-03/C1.
  **Layman:** Cancelling the password box and what follows is not automatically checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0173] **A full USB stick or save folder is not reported as full.**
  Review type: Codebase. Severity: MEDIUM. From: V-048 (RC-15, A5).
  src/worker/worker.cpp:169-196
  `df` is asked only about / /opt /usr /var and home; the save-setup
  output and GitHub folder are never passed.
  **Layman:** When a USB stick is full the app does not say so.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: worker.

- ✅ [GRND-0174] **No test that a restore choice is refused when it names an item, source, Flatpak source or setting the file lacks.**
  Review type: Test. Severity: MEDIUM. From: V-096 (T-22).
  src/carry/carrieditems.cpp:654-695 (used at src/worker/worker.cpp:672)
  notInFile asserts cover packages, Flatpak apps, mounts, shares, system
  parts only (tst_carry.cpp:979-1039, tst_carrysystem.cpp:332-342); none
  for items, zypperSources, flatpakRemotes, settings
  **Layman:** Nothing checks that asking to restore something the file lacks is refused.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0175] **No test for failed listings when restoring or saving, or for the drive free-space reading.**
  Review type: Test. Severity: MEDIUM. From: V-097 (T-23).
  src/carry/carrieditems.cpp:112,166,259,311;
  src/carry/carry.cpp:286-341,442
  [confirmed in part] grep tests: CouldNotTell hits in tst_carry only
  :830/:836; no readFolderSpace; no exit-7 or remotesProblem.
  **Layman:** What happens when the app cannot read lists or free space is not checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0176] **GitHub job failures are untested (list read, saving choices, warning, Copy/Open buttons, gh not starting).**
  Review type: Test. Severity: MEDIUM. From: V-108 (T-28).
  src/github/github.cpp:105;
  src/gui/githubpages.cpp:164-167,185,253-256,299-300,421-427
  fake gh "repo list" always succeeds (tst_github.cpp:41); wizard sets
  listDamaged by hand (:1196); no test clicks copy/openBrowser or makes
  the choices write fail
  **Layman:** What happens when a GitHub step goes wrong is not checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: github.

- ✅ [GRND-0177] **No test for cancelling the in-page password box, a run ending while it waits, or an install that exits with an error.**
  Review type: Test. Severity: MEDIUM. From: V-112 (T-21).
  src/gui/runpage.cpp:85-86,106-107,150-153
  tst_askpass.cpp:146-167 only presses Return;
  aFailedInstallLeadsNowhere (tst_wizard.cpp ~:1134) uses a program that
  fails to start; channel.refuse() is tested only directly (:110-120)
  **Layman:** Cancelling a password and failed installs are not checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0178] **No test of the folder-list item inside the wizard.**
  Review type: Test. Severity: MEDIUM. From: V-113 (T-29).
  src/gui/wizard.cpp:848-849,903
  FakeFolderListItem used only in the row test (tst_wizard.cpp:640);
  --set asserted only for hostname (:631)
  **Layman:** The folder list screen is not checked as part of the app.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0179] **No test for removable drives or drives already listed by label or partition ID.**
  Review type: Test. Severity: MEDIUM. From: V-125 (T-24).
  src/items/extradrivesitem.cpp:67-69,135-136
  tst_extradrivesitem.cpp:22-23 always sends partuuid:null and rm:false
  **Layman:** Removable and differently listed drives are not checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0180] **No test for which sleep settings file wins.**
  Review type: Test. Severity: MEDIUM. From: V-126 (T-25).
  src/items/hibernateitem.cpp:73-86
  tst_hibernateitem.cpp:102-107: main file is comment-only, drop-ins
  only under /etc with different names
  **Layman:** Nothing checks that the app picks the right sleep setting.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0181] **No test for a timer switched on by the system maker, or an idle earlyoom.**
  Review type: Test. Severity: MEDIUM. From: V-127 (T-26).
  src/items/wakeitem.cpp:60; src/items/memoryitem.cpp:75
  tst_wakeitem.cpp:30 writes only the /etc wants link;
  tst_memoryitem.cpp:104-110 only enabled+active
  **Layman:** Some ready-made timer and memory-guard setups are not checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0182] **No test that Extra drives is offered in the app.**
  Review type: Test. Severity: MEDIUM. From: V-128 (T-27).
  src/items/catalogue.cpp:157
  grep tests: no "extra-drives"/extraDrives
  **Layman:** Nothing checks that the Extra drives choice actually appears.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0183] **A hung worker would be counted as success by several tests.**
  Review type: Test. Severity: MEDIUM. From: V-133 (T-07).
  tests/tst_worker.cpp:432; tests/tst_github.cpp:98
  waitForFinished result ignored, then exitCode() is read (0 for an
  unfinished process); :514-520 and :549-556 assert only exit 0 and/or
  absences
  **Layman:** Some tests would report success even if the background helper froze.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0184] **The clean-up of a half-written save file is never tested.**
  Review type: Test. Severity: MEDIUM. From: V-134 (T-08).
  tests/tst_worker.cpp:928-937; fake tar ~:66-72;
  src/worker/worker.cpp:503
  Failing fake tar does "cat >/dev/null; exit 2" and writes nothing;
  test checks only the final output, which only the later mv creates
  **Layman:** Removing a half-written save file is never checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0185] **The password box Cancel test passes even if Cancel does nothing.**
  Review type: Test. Severity: MEDIUM. From: V-135 (T-09).
  tests/tst_askpass.cpp:68-74
  A new QDialog result() is 0 = Rejected, and that is the only assert
  **Layman:** The Cancel button on the password box is not really checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0186] **A failing password test would crash or hang the whole test program.**
  Review type: Test. Severity: MEDIUM. From: V-136 (T-10).
  tests/tst_askpass.cpp:102-104,116-118,132-137,158-165
  Each std::thread has a QTRY/QVERIFY that can return before join
  (terminate); :117 reads a plain variable written by the other thread;
  join at :165 waits without limit if Return stops submitting
  **Layman:** One failing test could stop all the other tests from running.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0187] **The bad firewall zone test also passes if no restore steps are produced at all.**
  Review type: Test. Severity: MEDIUM. From: V-137 (T-11).
  tests/tst_carrysystem.cpp:605-609
  Only assert is stepIndex(...)==-1; stepsOf returns an empty list when
  the item is missing or refuses
  **Layman:** A test would pass even if the restore did nothing at all.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0188] **The save-and-read-back test would miss lost source settings (enabled, refresh, signature check, key).**
  Review type: Test. Severity: MEDIUM. From: V-138 (T-12).
  tests/tst_carry.cpp:455-467 (sample :113-118); src/carry/carry.h:50-55
  Sample source leaves all four at struct defaults and the reader falls
  back to the same values (carry.cpp:565-572)
  **Layman:** The test would not notice if details of your software sources were lost.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0189] **"Drive added but not mounted now" test passes if nothing is added.**
  Review type: Test. Severity: MEDIUM. From: V-139 (T-13).
  tests/tst_extradrivesitem.cpp:164-173
  Only a loop asserting no step is "mount"; an empty step list passes
  **Layman:** A test about adding a drive passes even when no drive is added.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0190] **The low-memory killer settings file is only checked for not being empty.**
  Review type: Test. Severity: MEDIUM. From: V-140 (T-14).
  tests/tst_memoryitem.cpp:154
  QVERIFY(!inputFor(oomd.conf.d file).isEmpty()) is the only content
  assert on that file in tests/
  **Layman:** The test does not check what the memory-guard settings actually say.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0191] **The test that the GitHub sign-in code is never logged cannot realistically fail.**
  Review type: Test. Severity: MEDIUM. From: V-141 (T-15).
  tests/tst_github.cpp:459-475
  The separate worker is never given the code; FAKE_GH_CONTINUE is not
  written so sign-in never finishes; grep "logs" in src/gui finds no
  writer, so the state-folder assert would only catch a new GUI log
  there
  **Layman:** A test meant to keep your sign-in code private could hardly ever fail.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0192] **One failing wizard test can leave a changed PATH or theme behind and make later tests fail.**
  Review type: Test. Severity: MEDIUM. From: V-142 (T-16).
  tests/tst_wizard.cpp:589-612, 836-849; cleanup() :324-335
  PATH and theme restored only at the end of the test body; cleanup()
  restores neither
  **Layman:** One failing test can cause false failures in later ones.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0193] **"Nothing is deleted before you confirm" is not really checked.**
  Review type: Test. Severity: MEDIUM. From: V-143 (T-17).
  tests/tst_wizard.cpp:2074-2077; src/gui/wizard.cpp:461-465
  The call log is written by a child process and counted straight after
  click() with no event turn; no isRunning() assert
  **Layman:** The promise that nothing is deleted before you agree is not properly checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0194] **The saved-date-is-UTC test cannot fail on a computer set to UTC, such as the CI runner.**
  Review type: Test. Severity: MEDIUM. From: V-144 (T-18).
  tests/tst_wizard.cpp:1894-1912
  Test comment: "Red only where local time is not UTC"; no TZ set in the
  test, tests/CMakeLists.txt or local-ci.sh
  **Layman:** A date test cannot catch mistakes on some computers.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- ✅ [GRND-0195] **Failed firewall/printer saves and the desktop password route are untested.**
  Review type: Test. Severity: MEDIUM. From: V-147 (T-30).
  src/worker/worker.cpp:302,557,605; src/worker/privilege.cpp:23-31
  [confirmed in part] No fake failure for the system save steps (only
  FAKE_SUDO_FAIL); test env is empty (tst_worker.cpp:459) so sudo -A
  never runs.
  **Layman:** Some ways of saving printer and firewall settings are never checked.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: worker.

- ✅ [GRND-0196] **The list of folders that hold passwords is typed separately from the list of apps, so a newly added app could be treated as safe.**
  Review type: Debt. Severity: HIGH. From: V-086 (RD-01).
  src/carry/settingsgroups.cpp:30-69, 104-117
  Read both: every browser, Discord, SSH and GnuPG path in groups() is
  also in kSecrets; row.secret (142-144) uses only kSecrets, nothing
  ties the two
  **Layman:** A newly added app could have its passwords treated as safe to copy.
  Kind: refactor.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0197] **Startup checks run one at a time.**
  Review type: Codebase. Severity: HIGH. From: V-087 (RC-59).
  src/core/checkrunner.cpp:10-16; src/gui/wizard.cpp:682-697
  Plain for-loop over items. It runs off the window thread, so the
  window stays responsive; the wait is for results. No timing taken.
  **Layman:** The app could start faster.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: core.

- ✅ [GRND-0198] **The rules for folders that are off limits are written twice.**
  Review type: Debt. Severity: HIGH. From: V-088 (RD-03).
  src/github/github.cpp:122-142; src/items/networksharesitem.cpp:137-157
  Read both: same system list, /run/media exception and hidden-folder
  test; only the sharing side re-checks a resolved link (whyRefused,
  :168-175)
  **Layman:** Two copies of the same safety rule could drift apart.
  Kind: refactor.
  Source: review-2026-12-22.
  Lanes: github.

- ✅ [GRND-0199] **Removing saved passwords may be slow on a large setup.**
  Review type: Codebase. Severity: MEDIUM. From: V-092 (RC-62).
  src/carry/carry.cpp:798-818
  Read: loop over members x rows, with a scan of found secrets and each
  row path inside
  **Layman:** Removing saved passwords may take a long time.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0200] **Checking a large saved file may be slow.**
  Review type: Codebase. Severity: MEDIUM. From: V-093 (RC-63).
  src/carry/carry.cpp:676-689
  Read: each member is compared with every listed path
  **Layman:** Checking a large saved setup may take a long time.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: carry.

- 🚫 [GRND-0201] **Measuring settings sizes reads the same folders twice.**
  Review type: Codebase. Severity: MEDIUM. From: V-094 (RC-65).
  src/carry/carry.cpp:371-391
  Read: du run once with -b and again with --inodes over the same paths
  2026-12-23: measured, not worth it. du takes 0.13 s per pass at 50,000
  entries; since GRND-0203 the settings are sized while the package list
  is read, so the second pass is hidden.
  **Layman:** Working out settings sizes does the same work twice.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: carry.

- 🚫 [GRND-0202] **The saved file is listed several times over for each system part.**
  Review type: Codebase. Severity: MEDIUM. From: V-095 (RC-66).
  src/carry/systemparts.cpp:123-126;
  src/carry/carrieditems.cpp:344,390,449
  Read: two tar listings per call, called from check and again from
  applySteps
  2026-12-23: measured, not worth it. 50,000 members (100 MB): plain
  listing 0.09 s, verbose 0.23 s; about 1.3 s over a whole restore, all
  off the window thread.
  **Layman:** Restoring may be slower because the saved file is read over and over.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0203] **The save page gathers its four lists one after another.**
  Review type: Codebase. Severity: MEDIUM. From: V-101 (RC-61).
  src/main.cpp:133-139; src/gui/carrypages.cpp:116-119
  gatherPrograms, gatherSources, gatherSystem, gatherSettings called in
  sequence on one background thread.
  **Layman:** The save page could appear faster.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: core.

- ✅ [GRND-0204] **Reading your GitHub projects asks its questions one after another.**
  Review type: Codebase. Severity: MEDIUM. From: V-107 (RC-67).
  src/github/github.cpp:93-104
  auth status, api user and repo list run in series via context.run; the
  last two are independent once signed in.
  **Layman:** Listing your GitHub projects could be quicker.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: github.

- ✅ [GRND-0205] **The window can freeze while checking free space on a slow drive.**
  Review type: Codebase. Severity: MEDIUM. From: V-109 (RC-71 (carry
  page part)).
  src/gui/carrypages.cpp:311; src/carry/carry.cpp:442-456
  SavePage::refresh calls space() directly; it runs df then findmnt and
  waits (githubpages.cpp:401 is the same, left to the github area).
  **Layman:** The window can stop responding while looking at a slow drive.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0206] **The window can freeze while listing drives.**
  Review type: Codebase. Severity: MEDIUM. From: V-110 (RC-72).
  src/gui/preparepages.cpp:145; src/drives/drives.cpp:185-212
  lookAgain() calls survey() on the window thread; it runs lsblk and
  waits.
  **Layman:** The window can stop responding while it looks for drives.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0207] **The folder screen can freeze while it asks how much room a drive has.**
  Review type: Codebase. Severity: MEDIUM. From: V-111 (RC-71
  (githubpages part)).
  src/gui/githubpages.cpp:401; src/main.cpp:141;
  src/carry/carry.cpp:442-456
  refresh() calls readFolderSpace on the window thread: df then findmnt,
  each with the 20 s default limit.
  **Layman:** The window can stop responding while checking drive space.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: gui.

- ✅ [GRND-0208] **Checking some app bundles asks the package system once per package, which is slower than needed.**
  Review type: Codebase. Severity: MEDIUM. From: V-124 (RC-69).
  src/items/appitems.cpp:52-58
  Loop runs rpm -q per package (tree-sitter has 25), stopping at the
  first missing one; timed both forms with rpm
  **Layman:** Checking which apps are installed could be quicker.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0209] **Removing saved passwords rewrites the whole file twice.**
  Review type: Codebase. Severity: MEDIUM. From: V-145 (RC-64).
  src/worker/worker.cpp:727-731
  Two consecutive `tar --delete` steps (secret members, then the
  manifest) on the same file.
  **Layman:** Removing saved passwords does more writing than it needs to.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: worker.

- 🚫 [GRND-0210] **Projects are copied one at a time.**
  Review type: Codebase. Severity: MEDIUM. From: V-146 (RC-68).
  src/worker/worker.cpp:824-865
  Single for loop, each runStep blocks until the clone ends.
  2026-12-23: left for a decision. Copying at once changes the run page
  (one project at a time, "2 of 5", stop between projects, one ordered
  log). Recommendation: leave it, or allow up to 3 at once with a small
  design for showing several copies.
  User decision 2026-12-23: keep copying projects one at a time; closed
  with no change.
  **Layman:** Copying many projects could be quicker.
  Kind: perf.
  Source: review-2026-12-22.
  Lanes: worker.

- ✅ [GRND-0211] **Small fixes in the build and packaging code.**
  Review type: Codebase. Severity: LOW. From: V-049, V-050.
  - V-049 scripts/local-ci.sh:172-180; CMakeLists.txt:11, :151: The
  local check can pass without running any test
  - V-050 scripts/local-ci.sh:138-142: The real-account-name check skips
  part of the GitHub job code
  **Layman:** Minor repairs to how the app is put together for release.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: build.

- ✅ [GRND-0212] **Small build and packaging fixes in documents.**
  Review type: Document. Severity: LOW. From: V-151, V-152.
  - V-151 .github/workflows/ci.yml:44: Update the GitHub checkout step
  used by the build checks
  - V-152 scripts/ci-tools.env:25: Bring the pinned shell-script checker
  up to the version installed here
  **Layman:** Minor repairs to what is written about building the app.
  Kind: fix.
  Source: review-2026-12-22.
  Lanes: build.

- ✅ [GRND-0213] **Small fixes in the save and restore code.**
  Review type: Codebase. Severity: LOW. From: V-051, V-052, V-053,
  V-054, V-055, V-056, V-057, V-058, V-059, V-155.
  - V-051 src/carry/systemparts.cpp:183: A sub-volume line of automatic
  type is still carried
  - V-052 src/carry/carrieditems.cpp:554-567: Two saved drives that
  clash with each other are both added
  - V-053 src/carry/carrieditems.cpp:519-521: A later "fail" option can
  cancel the safety that lets the computer start without a drive
  - V-054 src/carry/systemparts.cpp:64-69: Shares written with other
  accepted spellings are skipped or restored look-only
  - V-055 src/carry/systemparts.cpp:79,81;
  src/worker/worker.cpp:556,562,569,597: The words Firewall and Printers
  show in English in other languages
  - V-056 src/carry/carrieditems.cpp:547;
  src/items/extradrivesitem.cpp:57-62: A drive the owner switched off in
  the start-up list can be added again
  - V-057 src/carry/carry.cpp:371-414: A file that is a second name for
  another shows "size unknown" and blocks Save if switched on
  - V-058 src/carry/carrieditems.cpp:390-392,449-451;
  src/worker/worker.cpp:347-375: A saved file that goes bad mid-run is
  reported as restored
  - V-059 src/carry/carry.cpp:759-762,676-681: A file name with a line
  break makes the whole save fail with a wrong message
  - V-155 src/carry/systemparts.cpp:239-240;
  src/items/networksharesitem.cpp:226-264: Gathering runs a full
  file-sharing check just to read one value
  2026-12-23: fixed in part (batch 8). Left: V-055 (Firewall/Printers
  names not translated, and stored in the saved file; needs wording and
  a translation pass).
  User decision 2026-12-23: new wording goes in now in English, with
  machine-drafted translations marked as drafts (V-055).
  2026-12-24: V-055 built: Firewall and Printers are named in the chosen
  language; saved files keep the English names (ee0b17a). New wording is
  a draft in every language.
  **Layman:** A handful of minor faults in saving and restoring your set-up.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0214] **Small test gaps in the save and restore tests.**
  Review type: Test. Severity: LOW. From: V-156, V-157, V-158, V-159,
  V-160, V-161.
  - V-156 src/carry/carry.cpp:153: Control characters in a settings path
  are not tested on their own
  - V-157 src/carry/carry.cpp:459-469: Unsafe or empty computer names in
  the file name untested
  - V-158 src/carry/carry.cpp:525,645-648: Missing/zero format and
  repeated or too many shares untested
  - V-159 src/carry/carrieditems.cpp:207,591: Restored Flatpak apps
  waiting for Flathub is not asserted
  - V-160 src/carry/carrieditems.cpp:465-470: Permissions step for
  classes.conf untested
  - V-161 src/carry/carrieditems.cpp:65-67: "and N more" shortening
  untested
  **Layman:** Adds missing automatic checks for saving and restoring.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: carry.

- ✅ [GRND-0216] **Small test gaps in the core and background helper tests.**
  Review type: Test. Severity: LOW. From: V-169, V-170, V-262, V-263.
  - V-169 src/core/selection.cpp:61,87-89: Two-step dependency chain
  untested in the selection tests
  - V-170 src/core/translations.cpp:52-60: Choosing the language from
  the system setting untested
  - V-262 src/worker/worker.cpp:811-813: No test for a projects folder
  that cannot be made
  - V-263 src/worker/worker.cpp:770-773,791-794: No test of the GitHub
  steps on an unsupported system
  **Layman:** Adds a few missing automatic checks behind the scenes.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: core, worker.

- ✅ [GRND-0217] **A small fix in the GitHub code.**
  Review type: Codebase. Severity: LOW. From: V-061.
  - V-061 src/github/github.cpp:72; src/gui/githubpages.cpp:65: A
  nonsense project size from GitHub is not checked before use
  **Layman:** One minor fault in how GitHub projects are handled.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: github.

- ✅ [GRND-0218] **A small test gap in the GitHub tests.**
  Review type: Test. Severity: LOW. From: V-197.
  - V-197 src/github/github.cpp:131: Removable-drive folders allowed
  under /run/media untested
  **Layman:** Adds one missing automatic check for the GitHub part.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: github.

- ✅ [GRND-0222] **Small test gaps in the setup item tests.**
  Review type: Test. Severity: LOW. From: V-231, V-232, V-233, V-234,
  V-235.
  - V-231 src/items/wakeitem.cpp:26-28,40-44: A changed timer file or
  same-named override is untested
  - V-232 src/items/hibernateitem.cpp:131-133: Unreadable memory size
  untested
  - V-233 src/items/extradrivesitem.cpp:149: Drive mounted under /media
  untested
  - V-234 src/items/appitems.cpp:25-28: "Flatpak not installed / did not
  answer" not asserted
  - V-235 src/items/appitems.cpp:54-55: Package check when rpm is
  missing untested
  **Layman:** Adds missing automatic checks for the set-up choices.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- ✅ [GRND-0229] **Small corrections to build and packaging comments.**
  Review type: Debt. Severity: LOW. From: V-153, V-154.
  - V-153 CMakeLists.txt:101 (Worker target at 122-124): A build-file
  comment sits over the wrong part
  - V-154 .github/workflows/ci.yml:36-37: An out-of-date note about how
  long the build check takes
  **Layman:** Notes inside the build files are brought up to date.
  Kind: doc-fix.
  Source: review-2026-12-22.
  Lanes: build.

- ✅ [GRND-0119] **Disk scheduler: the udev trigger fails under systemd 261, and the item is a suspected freeze cause.**
  Found 2026-11-07 on the user's reinstall. `udevadm trigger
  --attr-match=queue/rotational=1` fails under systemd 261 with "not
  a valid key name".
  Suspected, not confirmed: the desktop froze repeatedly after the
  restore. disk-scheduler was the only item not done on the old,
  freeze-free install. Under bfq, the memory-protection IOWeight
  drop-ins become live (app.slice 80 against session.slice 500). The
  rule was removed from the machine as a test; freezes became fewer,
  but the user has not ruled BFQ the cause (2026-11-07).
  Against it: the rule reached only the rotational disks, never the
  system SSD, which measured slow writes and was busy for much of the
  boot. The kwin hangs line up with I/O pressure that may be the
  SSD's. Decide the item's design once the cause is known.
  2026-11-20, the user: many of the reinstall's problems were likely
  the very cheap 4 TB drive used then, since returned. That weakens the
  BFQ suspicion; the udev trigger's failure under systemd 261 stands.
  User decision 2026-12-23: the disk-scheduler item stays offered but
  starts switched off until the freeze cause is known.
  2026-12-24: the trigger now narrows by drive name
  (--sysname-match=sd*), which systemd 261 accepts, and the item starts
  switched off, even from a saved file, until the freeze cause is known
  (2b1a293). The new command was dry-run only; a real apply needs root.
  **Layman:** The setting for spinning hard drives applies cleanly, and is checked as a possible cause of desktop freezes.
  Kind: fix.
  Source: reinstall-2026-11-07.
  Lanes: items.

## 0.7.1 — Review leftovers

Parts of the 2026-12-22 review left after 0.7.0: behaviour and design choices
for the user, larger refactors, and checks that need a real window. Moved here
by the user's decision of 2026-12-24.

- 🚧 [GRND-0215] **Small fixes in the core and background helper code.**
  Review type: Codebase. Severity: LOW. From: V-060, V-084, V-085,
  V-168, V-261.
  - V-060 src/core/filereader.cpp:35; src/carry/carry.cpp:690-694: A
  leftover connection file in the home folder makes the whole save fail
  - V-084 src/worker/worker.cpp:219-225: After installing, the "a
  software source was skipped" note does not say which one
  - V-085 src/worker/worker.cpp:615-621: The "changed while saving" note
  can name the wrong setting
  - V-168 src/main.cpp:113-156; src/gui/wizard.cpp:682-697: Changing
  language leaves the old round of checks running beside a new one
  - V-261 src/worker/worker.cpp:289, :367-370;
  src/carry/carrieditems.cpp:295-312: After restoring settings the whole
  saved file is compared again only to look for an error message
  2026-12-23: fixed in part (batch 8). Left: V-084 (naming the skipped
  software source: new wording), V-168 (needs a way to cancel the checks
  thread), V-261 (speed, not measured).
  User decision 2026-12-23: new wording goes in now in English, with
  machine-drafted translations marked as drafts (V-084).
  2026-12-24: V-084 built: a skipped software source is named (f1e87c3).
  Left: V-168, V-261.
  **Layman:** A few minor faults behind the scenes.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: core, worker.

- 🚧 [GRND-0219] **Small fixes in the wizard code.**
  Review type: Codebase. Severity: LOW. From: V-062, V-063, V-064,
  V-065, V-066, V-067, V-068, V-069, V-070, V-071, V-072, V-073, V-074,
  V-075, V-202.
  - V-062 src/gui/passwordchannel.cpp:33-46, :116-118: A slow sender on
  the password socket can freeze the window well past 2 seconds
  - V-063 src/gui/wizard.cpp:1007-1017: Dropping a saved setup can
  switch an item back on without the update it needs
  - V-064 src/gui/preparepages.cpp:243-247, 290, 346: On older (BIOS)
  computers a custom layout makes the tiny boot partition 102 MiB
  instead of 8
  - V-065 src/gui/wizard.cpp:755-757: Chinese, Japanese and Korean get
  one column even on a wide screen
  - V-066 src/gui/wizard.cpp:129: Starting with --lang de_DE shows
  German but the language box says English
  - V-067 src/gui/wizard.cpp:119-129: An unknown --lang shows English
  with a "draft translation" warning
  - V-068 src/gui/runpage.cpp:133-134, 218: A job with one step shows 0%
  the whole time
  - V-069 src/gui/preparepages.cpp:501: A file path in one error message
  may read scrambled in right-to-left languages
  - V-070 src/gui/preparepages.cpp:194, 202: Drive names in the
  BitLocker reminder may read scrambled in right-to-left languages
  - V-071 src/gui/folderlistfield.cpp:60; src/gui/wizard.cpp:1076-1077:
  Shared folders beyond the 20 limit are dropped without saying
  - V-072 src/gui/githubpages.cpp:42-55, 128;
  src/gui/wizard.cpp:654-657; src/gui/carrypages.cpp:116-122: Closing
  the window can quit while GitHub or the save-page gathering is still
  running in the background
  - V-073 src/gui/folderlistfield.cpp:79-83: An old "folder refused"
  message stays after Remove
  - V-074 src/gui/githubpages.cpp:302-303, 123, 148: Error text says "Go
  back" on a screen that can have no Back button
  - V-075 src/gui/githubpages.cpp:393, 397-413, 425-429: A "could not be
  written" message stays after choosing another folder
  - V-202 src/gui/wizard.cpp:713: Opening the GitHub job re-runs every
  check in the background
  2026-12-23: fixed in part (batch 8). Left: V-063 (saved-setup flow),
  V-065 (CJK column width, needs a look at the real window), V-071 and
  V-074 (new wording), V-075 (no hook to stand in for the file dialog),
  V-202 (design: removing the re-check leaves stale rows).
  User decision 2026-12-23: new wording goes in now in English, with
  machine-drafted translations marked as drafts (V-071, V-074).
  2026-12-24: V-071 and V-074 built (3041bb4). Left: V-063, V-065,
  V-075, V-202.
  **Layman:** A handful of minor faults in the screens you use.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- 🚧 [GRND-0220] **Small test gaps in the wizard tests.**
  Review type: Test. Severity: LOW. From: V-203, V-204, V-205, V-206,
  V-207, V-208, V-209, V-210, V-211, V-212, V-213.
  - V-203 src/gui/passwordchannel.cpp:114-117: No test for a password
  client that sends nothing
  - V-204 src/gui/wizard.cpp:331-335: "Still needs a value" message
  untested
  - V-205 src/gui/githubpages.cpp:301-305: Not-signed-in and no-projects
  notes untested
  - V-206 src/gui/githubpages.cpp:315: Keeping switches when the same
  list is read again is untested
  - V-207 src/gui/folderlistfield.cpp:60,103: Folder limit in the window
  untested
  - V-208 src/gui/carrypages.cpp:231-232: Printers switched on reaching
  the saved choices is untested
  - V-209 src/gui/wizard.cpp:210-212: First-page job choice following
  the run page is untested
  - V-210 src/gui/wizard.cpp:1008-1017: Clearing a saved setup while
  another choice includes the item is untested
  - V-211 src/gui/githubpages.cpp:391-392: Default projects folder
  untested
  - V-212 src/gui/githubpages.cpp:408: "Enough room" case not asserted
  - V-213 src/gui/themes.cpp:190-195: Startup with a saved theme that no
  longer exists untested
  2026-12-23: fixed in part (batch 8). Left: V-210 (saved-setup flow
  test).
  **Layman:** Adds missing automatic checks for the screens you use.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: gui.

- 🚧 [GRND-0221] **Small fixes in the setup item code.**
  Review type: Codebase. Severity: LOW. From: V-076, V-077, V-078,
  V-079, V-080, V-081, V-082, V-230.
  - V-076 src/items/extradrivesitem.cpp:215-216: If a drive cannot be
  looked into, it is treated as empty and its owner is changed
  - V-077 src/items/extradrivesitem.cpp:192-194;
  src/worker/worker.cpp:345-364: If the drives cannot be listed at apply
  time, the run still reports success
  - V-078 src/items/extradrivesitem.cpp:58-73: A drive already set up by
  hand in some spellings gets a second start-up entry
  - V-079 src/items/extradrivesitem.cpp:86 (and :51): A drive can be
  given a folder another drive already uses
  - V-080 src/items/networksharesitem.cpp:56-57, :255;
  src/gui/folderlistfield.cpp:53: A folder you already share can be
  added again when written slightly differently
  - V-081 src/items/networksharesitem.cpp:238, :302-312;
  src/worker/worker.cpp:293-295: A shared folder that appears later is
  not fully prepared until Samba restarts, and applying again is skipped
  - V-082 src/items/memoryitem.cpp:69-85; src/core/selection.cpp:21: RAM
  protection asks for a system update first even when it has nothing to
  install
  - V-230 src/items/extradrivesitem.cpp:214-217: Setting up extra drives
  runs a small shell script, which the design says never to do
  2026-12-23: fixed in part (batch 8). Left: V-079 second half
  (unreadable folder; needs a new file-reading function), V-081 (Samba
  share folders that appear later: design), V-230 (new step type or an
  accepted exception to the no-shell rule).
  User decision 2026-12-23: V-230 is accepted as a written exception to
  the no-shell rule (a fixed script, no user input); record it in
  docs/design.md.
  2026-12-24: V-230 exception recorded in docs/design.md (ce996e4).
  2026-12-24: V-079 second half built: an unreadable folder under /mnt
  counts as taken (canList). Left: V-081.
  **Layman:** A handful of minor faults in the individual set-up choices.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: items.

- 🚧 [GRND-0223] **Small repairs to the shared tests.**
  Review type: Test. Severity: LOW. From: V-244, V-245, V-246, V-247,
  V-248, V-249, V-250, V-251, V-252, V-253, V-254, V-255, V-256, V-257,
  V-258, V-259.
  - V-244 tests/tst_wizard.cpp:733-771: The window-size tests are too
  small to catch pages that overflow
  - V-245 tests/tst_wizard.cpp:820-825; src/gui/wizard.cpp:671-675: The
  window-height test does not check the test screen is tall enough to
  show the fault
  - V-246 tests/tst_wizard.cpp:1503-1508: One test waits a fixed two
  seconds
  - V-247 tests/tst_worker.cpp:679: A helper is counted as a test that
  checks nothing
  - V-248 tests/tst_worker.cpp:520: Forged-marker test would pass if the
  line were dropped
  - V-249 tests/tst_wizard.cpp:1344,1409,1423,1585,1603: Some tests
  crash instead of failing when a drive is not found
  - V-250 tests/tst_wizard.cpp:898,1144,1261,1475: Fixed waits and an
  unbounded loop in wizard tests
  - V-251 tests/tst_wizard.cpp:1968-1975: Missing-user test can pass
  without checking anything, and leaves USER empty
  - V-252 tests/tst_wizard.cpp:1663; tests/tst_github.cpp:272: Two tests
  fail if run as root instead of skipping
  - V-253 tests/tst_themes.cpp:98,122: Theme tests could overwrite the
  real settings if the temp folder fails
  - V-254 tests/tst_github.cpp:431,453-454: Token test checks only
  command arguments; one assert cannot fail
  - V-255 tests/tst_translations.cpp:166,273: Empty-translation case
  never happens; exit status not checked
  - V-256 tests/tst_hibernateitem.cpp:126-130: Hibernate "in order" test
  does not check order
  - V-257 tests/tst_networksharesitem.cpp:157: A folder test depends on
  the real home folder
  - V-258 tests/tst_worker.cpp:533,542; tests/tst_askpass.cpp:33-56;
  tests/tst_wizard.cpp:1897,1978: Some near-identical tests could be
  merged
  - V-259 tests/tst_worker.cpp:656,709,1019,1194;
  tst_appitems.cpp:37,94; tst_networksharesitem.cpp:295;
  tst_carry.cpp:350,388; t…: Some tests check several unrelated things
  and could be split
  2026-12-23: fixed in part (batch 8). V-250 partly: the endless loop is
  bounded; short fixed waits that check something does not happen are
  kept. Left: V-244, V-245 (window-size tests), V-257 (test reads the
  real home folder), V-258, V-259 (readability opinions; recommend
  closing without change).
  User decision 2026-12-23: V-258 and V-259 closed with no change.
  2026-12-24: V-257 built: the sharing tests use a temporary home
  folder. Left: V-244, V-245.
  **Layman:** Makes the automatic checks more trustworthy.
  Kind: review-fix.
  Source: review-2026-12-22.
  Lanes: tests.

- 🚧 [GRND-0224] **Tidy-ups in the save and restore code.**
  Review type: Debt. Severity: MEDIUM. From: V-098, V-099, V-100, V-162,
  V-163, V-164, V-165, V-166, V-167.
  - V-098 src/carry/carry.cpp:52-56; settingsgroups.cpp:89-94: The
  folders offered for saving are listed in two places with nothing
  linking them
  - V-099 src/carry/systemparts.cpp:88, 143-147;
  carrieditems.cpp:400-401: The firewall folder names are typed in three
  places
  - V-100 src/carry/systemparts.cpp:192-195; carrieditems.cpp:545-551;
  items/extradrivesitem.cpp:46-52: The drive list file is read by three
  separate pieces of code
  - V-162 src/carry/carry.cpp:212; carry.h:124: No note says why Flathub
  is left out of the saved app sources
  - V-163 src/carry/carrieditems.cpp:19; items/packman.cpp:8;
  carry/carry.cpp:308: The software sources folder path is typed three
  times
  - V-164 src/carry/systemparts.cpp:19; carrieditems.cpp:18;
  carry.cpp:20: The same ten-minute time limit is declared three times
  - V-165 src/carry/carrieditems.cpp:455-457: A service name is also
  used as the name of the program to install
  - V-166 src/carry/carrieditems.cpp:361: A number that decides where
  restored files land is unexplained
  - V-167 src/carry/carrieditems.cpp:465-470: No note says why two
  printer files get a new owner and permissions
  2026-12-23 (1f05d36): tidy-ups done in part with 0225, 0227, 0228,
  0230. Left: behaviour decisions V-083, V-129, V-121, V-172;
  user-visible text V-119, V-173, V-243 (translation pass); large
  refactors V-100, V-131, V-150, V-123; V-237 (readers differ).
  User decision 2026-12-23: new wording (V-119, V-173, V-243) goes in
  now in English, with machine-drafted translations marked as drafts.
  2026-12-24: V-119, V-243 and V-173 (filed under GRND-0225) built; new
  wording drafted in every language. Left: V-083, V-129, V-121, V-172
  (behaviour decisions); V-100, V-131, V-150, V-123 (large refactors);
  V-237.
  **Layman:** Housekeeping so the save and restore code is easier to look after.
  Kind: refactor.
  Source: review-2026-12-22.
  Lanes: carry.

- 🚧 [GRND-0225] **Tidy-ups in the core and background helper code.**
  Review type: Debt. Severity: MEDIUM. From: V-102, V-148, V-149, V-150,
  V-171, V-172, V-173, V-174, V-175, V-176, V-260, V-264, V-265, V-266.
  - V-102 src/main.cpp:151-154: Nothing explains why the window rebuild
  is delayed
  - V-148 src/worker/worker.cpp:546-550; also 355-359, 403-408, 777-780:
  The refused-password report is written four times, one in a different
  order
  - V-149 src/worker/worker.cpp:252, 395, 489, 769, 790: The
  unsupported-system check is copied five times
  - V-150 src/worker/worker.cpp:486-644: One very long function does
  every step of saving the setup
  - V-171 src/drives/drives.cpp:304; drives.h:112: A function accepts a
  setting it ignores
  - V-172 src/main.cpp:170-178 vs src/main.cpp:79-121: The separate
  password box sets up its language differently from the main window
  - V-173 src/main.cpp:242 (parser src/main.cpp:181-182): The help text
  does not mention opening the window
  - V-174 src/main.cpp:93, 200, 207: The test override for the system
  folder is read in three places
  - V-175 src/main.cpp:1-2; src/gui/wizard.h:45: Comments say parts are
  still to be built when all are built
  - V-176 src/core/filereader.h:29: Unused function: file reader base
  folder
  - V-260 src/worker/worker.h:33-35 vs worker.cpp:536-570, :596-608:
  Code comment wrongly says saving never needs the administrator
  password
  - V-264 src/worker/worker.cpp:385-389, 691-694, 866-870: The
  end-of-run message is built three times
  - V-265 src/worker/worker.h:87: A comment names a function that does
  not exist
  - V-266 src/worker/worker.cpp:697, 752: Two file-only jobs skip the
  system check without saying why
  2026-12-23 (1f05d36): tidy-ups done in part with 0225, 0227, 0228,
  0230. Left: behaviour decisions V-083, V-129, V-121, V-172;
  user-visible text V-119, V-173, V-243 (translation pass); large
  refactors V-100, V-131, V-150, V-123; V-237 (readers differ).
  2026-12-24: V-173 built (committed under GRND-0224).
  **Layman:** Housekeeping behind the scenes so the code is easier to look after.
  Kind: refactor.
  Source: review-2026-12-22.
  Lanes: core, worker.

- 🚧 [GRND-0226] **Small document corrections.**
  Review type: Document. Severity: MEDIUM. From: V-103, V-104, V-105,
  V-106, V-018, V-177, V-178, V-179, V-180, V-181, V-182, V-183, V-184,
  V-185, V-186, V-187, V-188, V-189, V-190, V-191, V-192, V-193, V-194,
  V-195, V-196.
  - V-103 docs/design.md:379-380; src/gui/themes.h:2-3: Docs and a code
  comment say the colour theme is forgotten on closing, but it is
  remembered
  - V-104 README.md:9-10,43; packaging/obs/obs-setup.sh (Leap_16.0
  repository only): No package download for openSUSE Leap 16.1, though
  the README promises "16 or later"
  - V-105 README.md:58-64: README: tell AppImage users what to type for
  the commands
  - V-106 README.md:6-23: README does not mention preparing a drive, one
  of the four main jobs
  - V-018 SECURITY.md:11-27: Security policy leaves out the password
  channel and the settings written into system folders
  - V-177 docs/specs/GRND-0065,0066,0073,0076,0078,0079:4 (header): Mark
  the finished feature specs as shipped, with their version
  - V-178 docs/design.md:75-86: Add hibernate-instead-of-sleep to the
  design list of System setup switches
  - V-179 docs/design.md:16, 388-395: Design leaves out the seventh
  success sign (copying GitHub projects)
  - V-180 docs/discovery.md:42: Say a drive can only be prepared from a
  supported openSUSE, not any Linux
  - V-181 docs/specs/GRND-0066-network-shares.md:4-9: Give the
  network-shares spec its labelled plain-English summary line
  - V-182 docs/decisions/README.md (last paragraph): Remove leftover
  template text saying there is no first decision record
  - V-183 README.md:66-67: README: say whose password it asks for
  - V-184 README.md:45-55: README: say the AppImage commands are typed
  in a terminal, in the download folder
  - V-185 README.md:48: README: say which computer processors are
  supported
  - V-186 docs/design.md:7; docs/discovery.md:7,17; CHANGELOG.md:9;
  SECURITY.md:8; docs/decisions/README.md (names workflow.md): Public
  documents point to private files readers cannot open
  - V-187 README.md:11-17: README: warn to keep the saved setup file off
  the drive being reinstalled
  - V-188 README.md:9-10: README: say whether and how changes can be
  undone
  - V-189 README.md:6-7: README: say the media codecs item adds the
  Packman software source
  - V-190 README.md:24-27,66-67: README: say where to report problems
  and where the log file is
  - V-191 README.md:61: README: list the language codes that --lang
  accepts
  - V-192 README.md:31: README: help the reader choose between the
  package and the AppImage
  - V-193 README.md:33-44: README: say the package adds Groundwork to
  the application menu
  - V-194 CHANGELOG.md:142-209 ([0.5.0]); ROADMAP.md:1913: Changelog
  misses that other users lost access to Groundwork's private folder
  - V-195 ROADMAP.md:2302 (store item GRND-0068): Roadmap still calls
  the hibernate item unreleased
  - V-196 docs/design.md:315-317; src/worker/worker.cpp:293-295: Design
  omits that a finished item is re-applied when its value changes
  2026-12-23 (7bf66f3): done except V-104 (no Leap 16.1 OBS repository
  yet; README sends 16.1 users to the AppImage) and V-195 (GRND-0068
  text in the roadmap store).
  **Layman:** Some of the written guides do not quite match what the app does.
  Kind: doc-fix.
  Source: review-2026-12-22.
  Lanes: docs.

- 🚧 [GRND-0227] **Tidy-ups in the wizard code.**
  Review type: Debt. Severity: MEDIUM. From: V-114, V-115, V-116, V-117,
  V-118, V-119, V-120, V-121, V-122, V-123, V-201, V-214, V-215, V-216,
  V-217, V-218, V-219, V-220, V-221, V-222, V-223, V-224, V-225, V-226,
  V-227, V-228, V-229.
  - V-114 src/gui/wizard.cpp:174, 219-221, 677: Which jobs need the
  system checks is spelled out in three places
  - V-115 src/gui/wizard.cpp:689, 950; src/gui/carrypages.cpp:116;
  src/gui/githubpages.cpp:45: Four copies of the background-task code;
  two do not wait for it at quit
  - V-116 src/gui/wizard.cpp:1112-1118, caller src/gui/wizard.cpp:468:
  An option reading "do not remove" actually deletes the whole file
  - V-117 src/gui/wizard.cpp:1020, 1064: A displayed sentence is also
  used as a hidden lookup key
  - V-118 src/gui/wizard.h:117,147; src/gui/wizard.cpp:416, 1061: Code
  notes cite spec sections without saying which document
  - V-119 src/gui/githubpages.cpp:306-307: The "first 1000" message has
  its own copy of the limit
  - V-120 src/gui/savedsetuppage.cpp:57, 65: Two comments describe
  window resizing that no longer exists
  - V-121 src/gui/preparepages.cpp:495-501: The drive-layout page saves
  its file differently from the other two pages
  - V-122 src/gui/carrypages.cpp:40,49; githubpages.cpp:32;
  preparepages.cpp:84,94; savedsetuppage.cpp:20,62: The same label and
  scrolling-page helpers are copied across pages
  - V-123 src/gui/savedsetuppage.cpp:52-179: One very long function
  builds the whole saved-setup page
  - V-201 src/gui/runpage.cpp:95-96 vs :102: Code comment puts the
  password field in the wrong place
  - V-214 src/gui/wizard.cpp:841, 856, 863, 1114;
  src/gui/githubpages.cpp:77, 82: The helper command line is assembled
  by hand six times
  - V-215 src/gui/wizard.cpp:288; Wizard m_saved: One name means two
  different things in the same file
  - V-216 src/gui/wizard.cpp:1130-1152; src/gui/wizard.h:180: A function
  name hides that it means "do not close yet"
  - V-217 src/gui/wizard.cpp:659-670: A window-size comment mixes past
  history with the current rule
  - V-218 src/gui/wizard.cpp:870-875, 887-890: The page-order comment
  leaves out the saved-setup page
  - V-219 src/gui/wizard.cpp:524-525, 536: A comment says Latin script
  is checked, but it is not
  - V-220 src/gui/wizard.h:78-79: A comment gives only one of the cases
  with no switch
  - V-221 src/gui/wizard.cpp:785-788: No reason given for handling
  carried items differently when switched on
  - V-222 src/gui/githubpages.cpp:57; preparepages.cpp:31;
  carrypages.cpp:37; carry.cpp:427; worker.cpp:195: File sizes are
  formatted by several separate copies
  - V-223 src/gui/askpassdialog.cpp:25-32: A name says "account" but may
  hold a whole prompt
  - V-224 src/gui/savedsetuppage.cpp:123, 130: One setting is defined
  and then silently replaced for Flathub apps
  - V-225 src/gui/savedsetuppage.cpp:162-167: The last branch is only
  for software sources but does not say so
  - V-226 src/gui/preparepages.cpp:332-335, 433-434: No note that a
  custom layout always uses the whole drive
  - V-227 src/gui/itemrow.h:1-3: A file comment names only one use of
  the reason line
  - V-228 src/gui/runpage.h:40: Unused function: list of run hints
  - V-229 src/gui/wizard.h:122: Unused function: read back the drive
  choice
  2026-12-23 (1f05d36): tidy-ups done in part with 0225, 0227, 0228,
  0230. Left: behaviour decisions V-083, V-129, V-121, V-172;
  user-visible text V-119, V-173, V-243 (translation pass); large
  refactors V-100, V-131, V-150, V-123; V-237 (readers differ).
  **Layman:** Housekeeping so the screen code is easier to look after.
  Kind: refactor.
  Source: review-2026-12-22.
  Lanes: gui.

- 🚧 [GRND-0228] **Tidy-ups in the setup item code.**
  Review type: Debt. Severity: MEDIUM. From: V-129, V-130, V-131, V-132,
  V-083, V-236, V-237, V-238, V-239, V-240, V-241, V-242, V-243.
  - V-129 src/items/antsterminalitem.cpp:29-35; oneupitem.cpp:27-33;
  appitems.cpp:49-51; core/systemidentity.cpp:66-77; src/items…: The
  system version file is read four ways, three of them breaking the
  stated rule
  - V-130 src/items/memoryitem.h:6; memoryitem.cpp:109: A code note says
  only apps can be closed when memory runs out, but another setting
  covers the whole system
  - V-131 src/items/antsterminalitem.cpp:82-93; oneupitem.cpp:60-71;
  claudecodeitem.cpp:66-76; nvidiaitem.cpp:81-99: The steps for adding a
  software source are written out four times
  - V-132 src/items/gamingextrasitem.cpp:29-31 (also amdvideo:39,
  antsterminal:68, appitems:53, nvidia:65, oneup:48, power:36, so…: The
  "is this program installed" check is copied into nine items
  - V-083 src/items/nvidiaitem.cpp:45; nvidiaitem.h:3-5;
  docs/research/2026-10-02-hardware.md:17-20;
  src/items/nvidiaitem.cpp:45: Some graphics card numbers get the older
  driver although the notes say they get none
  - V-236 src/items/logcapitem.cpp:77-83, 91-92: Say in the code why the
  log limit counts as done on SystemMaxUse alone (GRND-0056 decided it)
  - V-237 src/items/hibernateitem.cpp:59-65; memoryitem.cpp:40-47;
  drives/drives.cpp:270-279: Total memory is worked out by three
  separate pieces of code
  - V-238 src/items/extradrivesitem.cpp:203-205;
  networksharesitem.cpp:293; carry/carrieditems.cpp:525-527: The "add
  lines to a system file" step is written out three times
  - V-239 src/items/memoryitem.cpp:77-81: No note says why two settings
  stand for the whole memory protection
  - V-240 src/items/catalogue.cpp:155-159; catalogue.h:1-3: The order
  items are declared differs from the order they run
  - V-241 src/items/packman.cpp:74-80; packman.h:17: The general
  software-source lookup lives in a file named for one source
  - V-242 src/items/bootmenuitem.cpp:77: An assumed 5-second wait is not
  explained
  - V-243 src/items/bootmenuitem.cpp:11, 88-89, 102, 108: The 3-second
  wait is typed into three messages as well as the setting
  2026-12-23 (1f05d36): tidy-ups done in part with 0225, 0227, 0228,
  0230. Left: behaviour decisions V-083, V-129, V-121, V-172;
  user-visible text V-119, V-173, V-243 (translation pass); large
  refactors V-100, V-131, V-150, V-123; V-237 (readers differ).
  **Layman:** Housekeeping so the set-up choices are easier to look after.
  Kind: refactor.
  Source: review-2026-12-22.
  Lanes: items.

- 🚧 [GRND-0230] **Tidy-ups in the GitHub code.**
  Review type: Debt. Severity: LOW. From: V-198, V-199, V-200.
  - V-198 src/github/github.cpp:15; src/carry/systemparts.cpp:21;
  src/items/networksharesitem.cpp:33: The same folder-matching helper
  exists three times
  - V-199 src/github/github.cpp:171, 206, 211; github.h:28;
  src/worker/worker.cpp:831: The rule for a project folder name is
  written five times
  - V-200 src/github/github.cpp:100-106: A "list damaged" flag also
  covers GitHub failing or timing out
  2026-12-23 (1f05d36): tidy-ups done in part with 0225, 0227, 0228,
  0230. Left: behaviour decisions V-083, V-129, V-121, V-172;
  user-visible text V-119, V-173, V-243 (translation pass); large
  refactors V-100, V-131, V-150, V-123; V-237 (readers differ).
  **Layman:** Housekeeping so the GitHub part is easier to look after.
  Kind: refactor.
  Source: review-2026-12-22.
  Lanes: github.

## Backlog — no version yet

Items not yet placed in a release. Each moves into a version section once it is
scheduled.

- ✅ [GRND-0031] **RPM and OBS packaging.**
  Serves S2. After 0.1.0 (ADR-0002 keeps only the AppImage in 0.1.0).
  User request (2026-10-13): publish Groundwork on OBS as a
  subproject of home:milnet (as home:milnet:ants-terminal is), building
  for all three openSUSE flavours: Tumbleweed, Slowroll and Leap 16.
  Include the OBS publish in every release from now on. Ants Terminal's
  session already runs an OBS subproject; ask it for its spec file,
  _service and osc steps before building ours. Note: home:milnet and
  home:milnet:ants-terminal build no Slowroll tree today (404 checked
  2026-10-13), so the Slowroll repository must be added here.
  Progress (2026-10-13, 9d437fc): spec at packaging/opensuse/,
  scripts at packaging/obs/. home:milnet:groundwork exists (obs-setup.sh);
  OBS revision 2 (v0.3.0 source) built green on Tumbleweed, Slowroll and
  Leap 16.0, ctest 44/44 on each. Decisions: no staging project (a broken
  OBS build after a tag means a patch release); spec Version: and
  _service tag move through .claude/bump.json, and obs-submit.sh refuses
  them out of step; .changes lives on OBS only (osc vc), so no email in
  git. Left: (1) check the published repo answers at
  download.opensuse.org/repositories/home:/milnet:/groundwork/ (404 just
  after the build, publishing pending) and that rpmlint's
  branding-requires-unversioned filter took; (2) README Install gains the
  zypper addrepo route, and docs/ say how releases run the OBS step
  (after the tag is pushed: obs-submit.sh then obs-status.sh); (3) cut
  0.3.1 with cut-release, then run the OBS step, so the Slowroll fix
  ships everywhere.
  Resolved (2026-10-15, 0.3.1): the published repository answers on
  all three targets, and rpmlint's filter took (0 errors). README Install
  offers zypper addrepo per system (858889f); .claude/bump.json names the
  OBS step and checks osc in publish_precheck. 0.3.1 tagged and released
  with the AppImage; OBS revision 3 (v0.3.1) built green on Tumbleweed,
  Slowroll and Leap 16.0, ctest 44/44 on each (obs-status.sh exit 0).
  **Layman:** Makes the app installable from openSUSE's own software sources.
  Kind: package.
  Source: brief-2026-09-25.
  Lanes: packaging.
  Blocked-by: GRND-0012.

- ✅ [GRND-0080] **tst_wizard's OneUp test fails on a machine with OneUp installed.**
  offersOneUpOnlyWhenItIsInstalled sets PATH to /usr/bin:/bin for its
  "no oneup" half, but OneUp installs /usr/bin/oneup, so the button shows
  and the test fails there (seen 2026-10-15 on the code before GRND-0077).
  CI passes only because its runner has no OneUp. Fix: a PATH holding no
  oneup at all.
  Resolved (2026-10-15): the no-OneUp half now runs with an empty folder
  as PATH. Failed three times on the old test here, passes now.
  **Layman:** A check in Groundwork's tests wrongly fails on computers that already have OneUp.
  Kind: fix.
  Source: in-session-2026-10-15.
  Lanes: tests.

- 💭 [GRND-0083] **Item: Claude Desktop, with Cowork, once openSUSE is supported.**
  User request (2026-10-16): offer other Claude apps, such as Cowork.
  claude.com/download (read 2026-10-16): Claude Desktop for Linux is in
  beta for Ubuntu and Debian only, x64 and arm64; Chat, Claude Code and
  Cowork included; Computer Use and dictation not yet. "Support for
  additional distributions is coming in the future." Not offered until
  Anthropic supports openSUSE; community repackagings are not
  Groundwork's to install. Re-check the download page before each
  release.
  **Layman:** Install Anthropic's Claude Desktop app, which includes Cowork, once Anthropic makes it for openSUSE.
  Kind: feature.
  Source: user-request-2026-10-16.
  Lanes: items.

- ✅ [GRND-0087] **A full disk reads only as an exit code.**
  Found in GRND-0086's VM check (2026-10-29). Restoring the user's
  saved setup filled the VM's 24 GB root. The run page said "Installing
  your programs failed (exit code 8)" and "Copying your settings failed
  (exit code 2)"; only KDE's own notice said the disk was full. zypper's
  log says "needs 468MB more space on the /opt filesystem". Options:
  read that line and say it, or check free space before a carried
  install.
  Done (2026-10-29): after a failed step the Worker asks df for the
  free space on /, /opt, /usr, /var and the home folder. Under 1 GiB,
  the message adds "The disk holding / is full: 300 MiB free." beside
  the exit code. Asked after the failure so it holds in every language.
  tst_worker aFullDiskIsSaid locks it. Not done: a free-space check
  before a carried install starts.
  **Layman:** When the disk fills up during a run, Groundwork should say the disk is full, not show a number.
  Kind: ux.
  Source: grnd-0086-vm-check-2026-10-29.
  Lanes: worker, carry.

- ✅ [GRND-0089] **Carry: seven low-severity review findings.**
  Queued, not fixed: user ruling 2026-10-29 (fix HIGH and MEDIUM now,
  queue LOW). Each is in
  docs/reviews/review-code-2026-10-29/lane-01-carry.md § Low / Info:
  carrieditems.cpp:83-84 (mv overwrites an existing .repo),
  carry.cpp:460-475 (repeated alias), carry.cpp:74/498/535 (raw
  echo without isolated()), carry.cpp:619-627 (unbounded member read),
  carry.cpp:364-365 (findmnt failure skips the FAT check),
  carry.cpp:421-425 (format above INT_MAX), carrieditems.cpp:62-63
  (unparseable .repo passed over).
  Fixed 2026-10-29, all seven, each with a test proven red first.
  The .repo name clash and an unreadable .repo now read couldn't tell,
  so the Worker never overwrites or doubles a source. A repeated alias
  is skipped, saying why. A refused value is shown isolated, without
  control or direction characters. The member list and manifest are
  read up to kMemberListCap and kManifestCap (a new cap in
  CommandRunner). An unknown filesystem refuses a file over 4 GiB. A
  format past INT_MAX reads "newer Groundwork".
  **Layman:** Small edge cases in saving and reading a setup file: duplicate names, unusual values, very large files.
  Kind: review-fix.
  Source: review-code-2026-10-29.
  Lanes: carry.

- ✅ [GRND-0090] **Wizard: ten low-severity review findings.**
  Queued, not fixed: user ruling 2026-10-29. Each is in
  docs/reviews/review-code-2026-10-29/lane-02-wizard-gui.md § Low / Info:
  savedsetuppage.cpp:56 (manual delete of a parented child),
  wizard.cpp:76/263/316/394/413 (pages without Q_OBJECT),
  wizard.cpp:877 and carrypages.cpp:278 (choices files not owner-only),
  switch.cpp:85 (& in names becomes a mnemonic), carrypages.cpp:27 and
  savedsetuppage.cpp:71 (QLocale default), wizard.cpp:653/660/683
  (name without isolated()), savedsetuppage.cpp:67 (created with no
  offset), main.cpp:110 and wizard.cpp:570 (checks thread outlives
  main), wizard.cpp:863/899 (no single-instance guard),
  carrypages.cpp:66 (USER unset).
  Fixed 2026-10-29, all ten. A second window says one is open and
  closes. The state folder loses other users' access. Sizes and dates
  follow the chosen language. Item names in reasons are isolated. A
  created time with no offset reads as UTC. A Switch shows & as written,
  with no shortcut. The usual folder uses the account's name, not USER.
  The program's end waits for the checks and saved-file threads. The
  pages have Q_OBJECT, and the old scroll area goes by deleteLater. Each
  observable fix has a test that failed first.
  **Layman:** Small edge cases in the wizard window: file permissions, shortcuts in names, dates, two copies running at once.
  Kind: review-fix.
  Source: review-code-2026-10-29.
  Lanes: wizard.

- ✅ [GRND-0091] **Drives: four low-severity review findings.**
  Queued, not fixed: user ruling 2026-10-29. Each is in
  docs/reviews/review-code-2026-10-29/lane-03-drives.md § Low / Info:
  preparepages.cpp:426 (hibernate note shown whatever the switch says),
  drives.cpp:171-172 (a failed lsblk reads as no drives),
  drives.cpp:132 (size-0 drives left out, unstated in § 4.1),
  drives.cpp:82 (dm swap named differently by /proc/swaps).
  Fixed 2026-10-29, all four, each with a test that failed first.
  The hibernate note shows only while the switch is off, and the spec
  says GiB. A failed or garbled lsblk is a problem the drive page names
  (DriveSurvey::problem). A [SWAP] mount point reads as swap. The spec
  now states that a drive of size 0 is not offered.
  **Layman:** Small edge cases when preparing a drive: a note shown at the wrong time, empty card readers, a failed drive listing.
  Kind: review-fix.
  Source: review-code-2026-10-29.
  Lanes: drives.

- ✅ [GRND-0092] **Worker: four low-severity review findings.**
  Queued, not fixed: user ruling 2026-10-29. Each is in
  docs/reviews/review-code-2026-10-29/lane-04-worker-core.md § Low /
  Info: worker.cpp:127-129 (exit 106 inside a part gives no HINT),
  worker.cpp:146-150 (empty names list recursion), worker.cpp:72-77
  and markers.cpp:21 (echoed output can read as a marker),
  markers.h:24 and systemidentity.h:28/32 (parsers lack nodiscard).
  Fixed 2026-10-29, all four. A part of a split install that exits
  106 gives the skipped-source HINT, once a step (test red first). A
  command's line starting @@ is passed on with a leading space, so it
  never reads as a marker (test red first). installInParts refuses an
  empty name list; no item reaches it, so no red run. The three parsers
  are [[nodiscard]].
  **Layman:** Small edge cases in the part that installs things: an unreported restart hint, output that looks like a control line.
  Kind: review-fix.
  Source: review-code-2026-10-29.
  Lanes: worker.

- ✅ [GRND-0093] **Items: four low-severity review findings.**
  Queued, not fixed: user ruling 2026-10-29. Each is in
  docs/reviews/review-code-2026-10-29/lane-05-items.md § Low / Info:
  claudecodeitem.cpp:58-63 (disabled repository alias reused),
  claudecodeitem.cpp:27 and freezerecorderitem.cpp:53 (empty resource
  read), logcapitem.cpp:88-89 (extra journald keys beyond the spec),
  bootmenuitem.cpp:67/120 (check and apply match GRUB_TIMEOUT
  differently).
  Fixed 2026-10-29, all four. A disabled repository is switched on
  (usableRepository, zypper modifyrepo -e) for Packman, NVIDIA, OneUp,
  Ants Terminal and Claude Code, never added again (tests red first). The
  GRUB edit matches an indented line (real sed, red first). An empty
  built-in key or recorder script fails one step naming it; no red run,
  as both are compiled in. The log limit's sentence and design.md now say
  it also deletes entries older than three months and keeps 2 GB free:
  the settings came from the user's notes (GRND-0056), so the code was
  right.
  **Layman:** Small edge cases in a few items: a disabled repository, an empty key file, log limits, the boot menu timeout line.
  Kind: review-fix.
  Source: review-code-2026-10-29.
  Lanes: items.

- ✅ [GRND-0094] **Code style classes the checking tools raise.**
  Style-only classes from check-code --tree 2026-10-29, one item by
  the audit's rule: useStlAlgorithm, range-loop-detach,
  implicit-conversion-in-loop, shadowFunction, noExplicitConstructor,
  functionStatic, constVariablePointer, returnByReference,
  no-module-include, and the one-off performance hints
  (translations.cpp:57, carrypages.cpp:196, main.cpp:214). Raw lists:
  rerun check-code --tree.
  Fixed 2026-10-29: explicit constructors, renamed shadowing names,
  a const pointer, std::as_const or a const local on every
  range-loop-detach site, QJsonValue loops by value, and the three
  one-off hints. 11 loops became std algorithms; 16 with side effects
  or several exits carry a cppcheck-suppress. Left on purpose:
  functionStatic on CommandRunner::run, which tests substitute through
  CheckContext. cppcheck, clazy and clang-tidy rerun clean on the named
  classes; a -Wshadow build found no new hiding names; full gate passed.
  **Layman:** Tidy-ups the checking tools suggest that change no behaviour.
  Kind: refactor.
  Source: check-code-2026-10-29.
  Lanes: all.

- 🚫 [GRND-0095] **Review the changed tests for 0.5.0.**
  review-code sends changed test files to review-tests:
  tests/CMakeLists.txt, tst_carry.cpp, tst_claudecodeitem.cpp,
  tst_drives.cpp, tst_wizard.cpp, tst_worker.cpp. Also from
  verify-delivery 2026-10-29: no test covers changing the language
  while checks or gathering run (fixes 36f819f, 6009c39), nor the
  non-Flathub sources line on the saved-setup page.
  Dropped 2026-10-29: the user confirmed the 2026-10-07 ruling that
  this project runs no reviews. Each fix made for 0.5.0 on 2026-10-29
  has a test run red first.
  **Layman:** Check that the tests added for 0.5.0 really test what they claim.
  Kind: test.
  Source: review-code-2026-10-29.
  Lanes: tests.

- 📋 [GRND-0096] **Claude Code row: say Ants Terminal offers it, once a release does.**
  Blocked until an Ants Terminal release carrying ANTS-5744 is tagged
  (planned 0.8.0, no date; Ants Terminal session, 2026-10-29). Put back
  alsoOfferedBy() returning ants-terminal in
  src/items/claudecodeitem.h, restore the tst_claudecodeitem check
  (removed in 3d2d019), and re-add the CHANGELOG sentence. Consider
  tying the row to the installed Ants Terminal version rather than its
  switch.
  **Layman:** When Ants Terminal can install Claude Code itself, say so on the Claude Code row again.
  Kind: enhancement.
  Source: close-findings-2026-10-29.
  Lanes: items.

- ✅ [GRND-0097] **Carry: a source name with a control character is gathered, then refused.**
  Found next door by the carry fix (08d344a), same class as that
  finding: gathering does not apply the reader's name check, so such a
  source is saved and then refused on the new install. Fix: check the
  name when gathering, as 08d344a does for keys and priority.
  Fixed 2026-10-29: gathering refuses a source whose name holds a
  control character, as the reader does, with a row naming it (test red
  first). The alias pattern and an empty name were already handled by
  parseRepoFile, which refuses the first and names the second by its
  alias; spec § 4.3 now lists the name rule.
  **Layman:** A software source with an odd character in its name is saved but cannot be put back.
  Kind: review-fix.
  Source: close-findings-2026-10-29.
  Lanes: carry.

- ✅ [GRND-0098] **Clearing a saved setup does not restore what a kept item switched off.**
  Found by the wizard fix (bb1c77b): an item a kept item's includes()
  switched off stays off after the saved setup is cleared. Live case:
  ants-terminal switches dev-tree-sitter off.
  Fixed 2026-10-29: the saved setup records what its items switched
  off by including it (SavedSetup::switchedOff), and clearing it switches
  those back on unless a choice that stays includes them. Test red
  first, with a kept terminal including a parser the user had on.
  **Layman:** Switching off a saved setup can leave an item off that the saved setup turned off.
  Kind: review-fix.
  Source: close-findings-2026-10-29.
  Lanes: wizard.

- ✅ [GRND-0099] **Worker: an unselected dependency that cannot tell does not block.**
  Open questions in
  docs/reviews/review-code-2026-10-29/lane-04-worker-core.md: an
  unselected dependency whose check reads "couldn't tell" does not
  block its dependant, and the find(dep) lookup has no null check.
  Verify each before fixing.
  Fixed 2026-10-29. Both open questions verified real. A dependency
  left out of the run now blocks unless its check reads already done or
  not needed here, so "couldn't tell" blocks (test red first: flathub
  ran with system-update unsure). A dependency missing from the
  catalogue blocks by its id instead of dereferencing null; no catalogue
  holds one today (orderProblems guards it), so no red run. design.md,
  Step results, says so.
  **Layman:** A step can run even though something it needs could not be checked.
  Kind: review-fix.
  Source: close-findings-2026-10-29.
  Lanes: worker.

- ✅ [GRND-0100] **A Discord saved per user is installed twice on restore.**
  Found in GRND-0088's VM check (2026-10-29), run 1. The saved file kept
  the Discord item and com.discordapp.Discord with "installation":
  "user". On restore the Discord item installed it system-wide, then
  carried-flatpaks installed the user copy too: flatpak list showed it
  in both installations (about 600 MB more). Other catalogue Flatpak
  items saved per user would do the same.
  Fixed 2026-10-29: carried-flatpaks counts an app as present in
  either installation, as the catalogue's Flathub items already do, so a
  Discord the Discord item installed for everyone is not installed again
  just for the user. Test red first. Spec GRND-0079 § 4.1's table says
  so. Not yet run in a VM.
  VM-checked 2026-10-29 on a fresh Tumbleweed VM, the AppImage built
  from b339eb0: a file keeping app-discord and com.discordapp.Discord
  for the user ran system-update, flathub, app-discord, then
  carried-flatpaks read "Already done."; flatpak list showed Discord
  once, system.
  **Layman:** Restoring a saved setup can install the same Flatpak app twice, once for everyone and once just for you.
  Kind: fix.
  Source: grnd-0088-vm-check-2026-10-29.
  Lanes: carry, catalogue.

- ✅ [GRND-0101] **A Flatpak base app is saved as an app and fails on restore.**
  Found in GRND-0088's VM check (2026-10-29), run 1. The save listed
  io.qt.PySide.BaseApp as an app. Restoring it failed: "Multiple refs
  match 'io.qt.PySide.BaseApp', unable to proceed in non-interactive
  mode". A base app is something other apps build on, not one a person
  runs; the save could leave it out, or the install could name a branch.
  Fixed 2026-10-29: a Flatpak id ending .BaseApp is left out when
  saving (parseFlatpakApps) and dropped without a word when reading a
  file saved before. Test red first. Spec GRND-0078 § 4.2 says so. Not
  yet run in a VM.
  VM-checked 2026-10-29 in the same run: the file also kept
  io.qt.PySide.BaseApp; it was dropped on reading, the run ended with no
  failure, and no BaseApp was installed.
  **Layman:** Your saved file lists a Flatpak building block as if it were an app, and it fails to come back.
  Kind: fix.
  Source: grnd-0088-vm-check-2026-10-29.
  Lanes: carry.

- ✅ [GRND-0102] **The password box can be lost behind the main window.**
  Seen in GRND-0088's VM check (2026-10-29), run 1, on KDE Plasma
  Wayland with the window maximised. A click on the main window after
  Apply raised it over the password box. The box has no taskbar entry,
  so the run showed "working…" with nothing to say it waited for a
  password; minimising the main window found it. In run 2, untouched,
  the box stayed on top. Likely cause: the box is a separate process
  with no parent window. Not yet confirmed outside a VM.
  Fixed 2026-10-29: the run page listens on a socket in a folder only
  the user can open (PasswordChannel), and askpass mode asks it, so the
  box opens as the window's own modal child. With no window listening,
  askpass mode shows its own box. Tests: tst_askpass
  theWindowShowsTheBoxAsItsOwn, cancelInTheWindowReadsAsCancel,
  noWindowLeavesTheBoxToAskpass. Not yet tried on a real Plasma Wayland
  desktop.
  **Layman:** If you click the main window while Groundwork asks for your password, the password box can hide behind it with no way to find it.
  Kind: ux.
  Source: grnd-0088-vm-check-2026-10-29.
  Lanes: gui.

- ✅ [GRND-0103] **The release recipe does not name the AppImage it attaches.**
  Found cutting 0.5.1 (2026-10-29). .claude/bump.json has no
  artifacts field, so cut-release would attach nothing, while 0.4.0 and
  0.5.1 each attached build/appimage/Groundwork-x86_64.AppImage, built by
  hand with packaging/appimage/build-appimage.sh from the tagged tree.
  Fix: add an artifacts entry and a recipe todo that builds the AppImage,
  so a release cannot ship without it or with one built from another
  commit.
  Fixed 2026-10-29: .claude/bump.json now names
  build/appimage/Groundwork-x86_64.AppImage in artifacts, and a todo
  deletes any earlier AppImage, then builds it from the bumped tree.
  Not yet exercised by a real release; the next cut-release run is the
  first.
  **Layman:** The release steps forget to say that the download file must be built and attached.
  Kind: chore.
  Source: cut-release-2026-10-29.
  Lanes: packaging.

- ✅ [GRND-0104] **The window opens wide, not narrow and the screen's full height.**
  Opened at the welcome page's own width, rows wrapped until fitting
  them took the screen's height. It opens a hundred characters wide,
  or two thirds of a smaller screen.
  **Layman:** Groundwork opens wide enough that its rows don't wrap so much, so it no longer stretches to the full height of the screen.
  Kind: fix.
  Source: user-report-2026-10-29.

- ✅ [GRND-0105] **After a run, a button goes back to the choices.**
  The run page is the last page and offers only Finish, so a run that
  skipped everything (an item already installed) leaves no way to
  pick again. The button re-runs the checks and returns to the first
  level page.
  Shipped 2026-10-30: "Back to my choices" on the setup run page
  (Wizard::backToChoices) checks again, forgets a saved setup, rebuilds
  the rows and goes back to the first level page; RunPage::cleanupPage
  empties the page.
  **Layman:** Once a run finishes, a 'Back to my choices' button re-checks the system and returns to the item lists, so you can pick more without restarting.
  Kind: ux.
  Source: user-report-2026-10-29.

- ✅ [GRND-0106] **RAM protection counts a running earlyoom as done.**
  The check knew only systemd-oomd, so a machine guarded by earlyoom
  read "not done", and applying would have added a second watchdog.
  **Layman:** If earlyoom already guards your memory, Groundwork says RAM protection is done instead of offering a second, competing watchdog.
  Kind: fix.
  Source: user-report-2026-10-29.

- ✅ [GRND-0107] **Calmer wake ignores maintenance jobs that are switched off.**
  A disabled packagekit-background timer, with no delay, kept the
  item "not done" on a machine where every running timer had one.
  **Layman:** A maintenance job that is switched off never runs, so it no longer makes 'Calmer wake' read as not done.
  Kind: fix.
  Source: user-report-2026-10-29.

- ✅ [GRND-0108] **The run page asks for the password in a field of its own, not a box.**
  GRND-0102 made the askpass box the window's own dialog. The user
  asked on 2026-10-29 for a field built into the run page instead.
  PasswordChannel already brings the request to the window; the page
  shows a field and OK and Cancel in place of the dialog. Askpass mode
  outside the window keeps its own box.
  Shipped 2026-10-30: the run page shows the box's own form in place
  (RunPage::askPassword); PasswordChannel hands the request over with
  asked() and takes reply() or refuse().
  **Layman:** When Groundwork needs your password, the 'Setting up' page shows a password field in place, so nothing pops up.
  Kind: ux.
  Source: user-request-2026-10-29.

- ✅ [GRND-0109] **The window keeps one size from step to step.**
  The user, 2026-10-30: the window changes size at every step and is
  seen to close and reopen. Wizard::fitRows grew it on each step change
  and, on Wayland, hid and showed it to be placed afresh (GRND-0075).
  Open it at its full height, within the screen, and never resize it.
  Shipped 2026-10-30: fitRows is gone, so no step resizes or re-shows the
  window. The user saw it hold on Plasma Wayland the same day, and asked
  for it shorter than the screen's full height: it now opens forty-eight
  lines tall, within a smaller screen. Forty-four showed six rows on this
  machine and not on GitHub's runner, whose font differs.
  **Layman:** The window no longer changes size or vanishes and reappears when you move to the next step.
  Kind: ux.
  Source: user-request-2026-10-30.
  Lanes: gui.

- ✅ [GRND-0110] **A wider window shows the rows in two columns.**
  The user, 2026-10-30, on the forty-eight-line height (GRND-0109): the
  width can be expanded and columns added to organise the layout better.
  The level pages lay rows out in two columns when the window has room
  for them, and in one when it does not, such as at a large font.
  Shipped 2026-10-30: the window opens a hundred and fifty characters
  wide, within two thirds of a smaller screen, and the level pages show
  two columns from a hundred and twenty characters. The saved-setup page
  keeps one column.
  **Layman:** The window opens wider and puts the choices side by side, so you scroll less.
  Kind: ux.
  Source: user-request-2026-10-30.
  Lanes: gui.

- ✅ [GRND-0111] **Changing the shared folders should not need a system update.**
  Seen in GRND-0066's VM run, 2026-10-30. The item says it installs
  packages, so it depends on the system update, and UpdateItem::check
  never reads done. Applying the same list or a changed one therefore runs
  the update first, though Samba and wsdd are already there. Any item with
  installsPackages behaves this way once its packages are installed; this
  one is the first a user would apply repeatedly. Needs a design choice:
  let an item say at apply time that it installs nothing.
  Shipped 2026-10-30. An item's check can now set nothingToInstall; the
  wizard and the Worker then drop the preparation for it, and its
  declared dependencies stay. Only the network-shares item sets it so
  far. Tested with fakes; not yet tried in a VM.
  Amends docs/specs/GRND-0066-network-shares.md § 4.7.
  **Layman:** Adding a shared folder later also installs every waiting update, which can take a long time.
  Kind: ux.
  Source: grnd-0066-vm-run-2026-10-30.
  Lanes: items, core.

- ✅ [GRND-0112] **A saved setup treats more sign-in folders as secrets.**
  gatherSettings offers every hidden entry in the home folder, and only
  kSecrets (src/carry/settingsgroups.cpp) marks one secret. .claude
  (holds .credentials.json), .config/osc and .oscrc are not listed, so a
  small one starts switched on with no warning. Check .npmrc, .pypirc
  and .cargo the same way. The user's own .claude is 19 GB, so it starts
  off by size, and their oscrc keeps its password in the keyring: neither
  is exposed today (read 2026-10-30).
  Shipped 2026-11-04: kSecrets gains .claude, .claude.json,
  .config/osc, .oscrc, .npmrc, .pypirc and .cargo, and GRND-0078's spec
  lists them. tst_carry::secretsStartSwitchedOff covers each.
  **Layman:** Folders holding your Claude or OBS sign-in start switched off and warn you, as SSH keys already do.
  Kind: security.
  Source: code-read-2026-10-30.
  Lanes: carry.

- ✅ [GRND-0113] **Tools for Claude Code row offers osc too.**
  The user needs git and osc on the new install (2026-10-30). The
  dev-claude-tools row installs git and gh; no row installs osc, so today
  it arrives only through a saved setup's programs list. Decide whether
  it belongs in that row or in a row of its own: most users do not
  publish to OBS.
  Decided (user, 2026-11-04): a row of its own, off by default, beside
  the Tools for Claude Code row.
  Done 2026-11-06: row `dev-osc` after `dev-claude-tools`, off by
  default. Leap 16.0 builds osc in openSUSE:Backports:SLE-16.0.
  **Layman:** A fresh install can get the OBS command-line tool from one switch, without a saved setup.
  Kind: enhancement.
  Source: user-request-2026-10-30.
  Lanes: items.

- ✅ [GRND-0068] **Item: hibernate instead of sleep, where sleep is unreliable.**
  From SYSTEM_OPTIMISATIONS.md, sections 1 and 2, and the owner's set-up
  script: resume= on the kernel command line, HibernateMode=shutdown,
  suspend masked. Needs a design first: swap at least as large as
  memory, Secure Boot's lockdown blocks hibernation, and a wrong
  resume= can stop the machine waking. Pairs with GRND-0055.
  Decided (user, 2026-11-04): offer it only where swap already holds
  all of memory and Secure Boot is off; never touch swap or partitions;
  off by default; the row says why when it cannot be offered. A spec
  comes next, since a wrong resume= stops the machine waking. Moved out
  of 0.6.0 so that release need not wait for it (user, 2026-11-04).
  Decided (user, 2026-11-06): the item never touches the kernel command
  line or boot loader. It is offered only where the running kernel
  already resumes from a swap partition that holds all of memory
  (/sys/power/resume); otherwise the row says why. With nothing hard to
  undo left, spec-format.md § 1 needs no spec; built directly.
  Shipped 2026-11-06: hibernate-not-sleep, a System setup row that
  starts off. It writes
  /etc/systemd/sleep.conf.d/99-groundwork-hibernate.conf (suspend off,
  hibernate on, HibernateMode=shutdown). Suspend targets are not masked:
  AllowSuspend=no already makes systemd refuse to sleep, so the one file
  is the whole undo. Shipped in 0.6.1.
  **Layman:** The computer can save everything and switch off, then carry on where it left off, for machines where sleep does not work.
  Kind: feature.
  Source: user-request-2026-10-10.
  Lanes: items, gui.

- ✅ [GRND-0116] **Faster gate: a compiler cache on GitHub and parallel tests.**
  ci_report and ci-gate, 2026-11-05: ci.yml has no compiler cache,
  and scripts/local-ci.sh runs ctest without -j. The GitHub median rose
  from 2m11s to 3m23s over five runs. Parallel tests need each test's
  fake programs and state folders to be separate first.
  Shipped 2026-11-06 in 5ea1237. The tests needed no change: each one
  that writes already uses its own temporary folder. Local test leg 12.6
  s to 3.4 s. GitHub: 3m40s with an empty cache, 46 s with it warm
  (rerun of run 42185293392).
  **Layman:** The checks before each push finish sooner.
  Kind: chore.
  Source: claude-config-ci-tune-2026-11-05.
  Lanes: ci.

- ✅ [GRND-0117] **tst_translations checks every translation keeps its %N and &amp; marks.**
  claude-config's translate-review --check-only does this (all 14 files
  passed, 2026-11-05), but it lives in ~/.claude, so GitHub's runner
  cannot run it. A check in tst_translations runs everywhere.
  Done (2026-11-06): translationsKeepTheirMarks in tst_translations. Every
  translated form keeps the English's %1-style marks and & shortcuts;
  %n is not required in a plural's first forms, but the last must hold
  it. Qt's \w needs UseUnicodePropertiesOption, or Arabic shortcuts
  read as missing. Proved by breaking six translations one at a time:
  all six fail the test.
  **Layman:** A translation that drops a name or a number from a message is caught before release.
  Kind: test.
  Source: claude-config-translate-review-2026-11-05.
  Lanes: i18n.

- ✅ [GRND-0118] **Network shares: a missing parent folder no longer stops Samba being enabled.**
  Found 2026-11-07 on the user's reinstall. network-shares runs
  `restorecon --` on every parent of each shared folder (GRND-0114).
  A parent that does not exist makes restorecon fail, which failed
  the item, so Samba was never enabled. Label only the parents that
  exist, and name any shared folder that is missing.
  Done (2026-11-20): only parents that exist are labelled, and the
  row names a shared folder it cannot find. aMissingFolderIsNamedNotLabelled
  failed on the old code (it labelled /mnt/gone) and passes now.
  **Layman:** Sharing a folder still works when part of its path is missing, and Groundwork names the missing folder.
  Kind: fix.
  Source: reinstall-2026-11-07.
  Lanes: items.

- 📋 [GRND-0120] **Saving: Flatpaks installed from a local bundle are named as "can't be carried".**
  Found 2026-11-07. A Flatpak installed from a local bundle has a
  remote named "<name>-origin", which a new install does not have.
  Saving records it as installable. Name it "can't be carried" at
  save time instead.
  **Layman:** An app installed from a downloaded file is listed as one you must reinstall yourself, instead of failing on restore.
  Kind: fix.
  Source: reinstall-2026-11-07.
  Lanes: carry.

- ✅ [GRND-0121] **Settings restore: a symlink in the archive comes back as a link, not an empty file.**
  Found 2026-11-07. `.config/autostart/ants-stats-tray.desktop`, a
  symlink in the archive, was restored as an empty file with mode
  000. That is tar's delayed-symlink placeholder, never replaced by
  the link.
  **Layman:** Shortcuts inside your saved settings come back working after a reinstall.
  Kind: fix.
  Source: reinstall-2026-11-07.
  Lanes: carry.

- ✅ [GRND-0122] **Run page: a progress bar and a large, high-contrast "now doing" line.**
  The user, who is partially sighted, could not tell which item was
  running during the 2026-11-07 restore. Add a progress bar, and a
  line naming the item now running in large, high-contrast text.
  **Layman:** While Groundwork works, you can see at a glance how far along it is and which step it is on.
  Kind: accessibility.
  Source: user-request-2026-11-07.
  Lanes: gui.

- 📋 [GRND-0123] **Freeze recorder: log which processes and disks are busy while pressure rises.**
  Asked by the claude-c0 session (~/.claude) during the 2026-11-07
  freeze investigation, for GRND-0058's recorder. While pressure is
  rising, log per-process read and write deltas, and per-disk busy %
  and in-flight count. Say when a busy disk has no matching process.
  **Layman:** After a freeze, the log shows which program and which disk were busy, not only that the disk was slow.
  Kind: enhancement.
  Source: peer-request-2026-11-07.
  Lanes: items.

- 📋 [GRND-0231] **Item group: fix common problems — repair the package database, refresh software sources, clear a stuck update lock, restart sound.**
  Seen in CachyOS Hello ("Remove db lock", "Reset keyrings"), Bazzite Portal ("Restart PipeWire service"), Chris Titus WinUtil (repair tools).
  Design question: an item checks itself first; a repair has no "done" state, so it needs a one-shot kind of row.
  **Layman:** Buttons that fix the usual "updates are stuck" or "no sound" problems without typing commands.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: items.

- 📋 [GRND-0232] **Item: free up disk space — clear the download cache, list packages nothing needs, remove unused Flatpak runtimes.**
  Seen in CachyOS Hello ("Clear package cache", "Remove orphans"), EndeavourOS Welcome, Bazzite (system clean-up). Removing unneeded packages must list them and ask first.
  **Layman:** Gets back disk space used by leftovers, after showing you what would go.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: items.

- 📋 [GRND-0233] **Help bundle: one button saves the log and system details in one file to attach to a problem report.**
  Seen in Bazzite ("Collect system logs") and EndeavourOS (log upload). Holds the openSUSE version, hardware, graphics driver, software sources and the last run log. Must leave out personal data (security.md section 2).
  **Layman:** Makes asking for help easy: one file holds what a helper needs to see.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: core, gui.

- 📋 [GRND-0234] **Take a snapshot just before applying, and say how to go back to it.**
  Seen in Win11Debloat and O&O ShutUp10 (restore point offered on the review screen) and Bazzite ("Rollback"). zypper already takes snapshots around its own runs; one labelled "before Groundwork" also covers changes made without zypper. Needs snapshots on (GRND-0017).
  **Layman:** Gives a way back if a change goes wrong, since Groundwork has no undo.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: worker, items.

- 📋 [GRND-0235] **NVIDIA item: check it against Leap 16, which installs the open NVIDIA driver by default.**
  Leap 16.0 release notes: the open driver and NVIDIA repository are installed on supported cards. Check the row reads done there and does not add a second driver.
  **Layman:** Makes sure the graphics card row agrees with what Leap 16 already set up.
  Kind: investigate.
  Source: research-2026-12-23.
  Lanes: items.

- 💭 [GRND-0236] **NVIDIA: choose between the open and closed driver, and the driver series, per card.**
  Seen in Linux Mint Driver Manager and Nobara Driver Manager.
  **Layman:** Lets you pick which NVIDIA driver to use, and switch back.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: items.

- 📋 [GRND-0237] **Protect the saved setup file with a password.**
  Seen in SaveDesktop ("archive protection with password"). Settings holding passwords or keys start switched off today (GRND-0112); with a locked file they could be offered.
  **Layman:** Lets you carry saved passwords and keys safely, since the file is locked.
  Kind: security.
  Source: research-2026-12-23.
  Lanes: carry.

- 💭 [GRND-0238] **Carry personal files too, with folders to leave out.**
  Seen in Linux Mint Backup Tool and macOS Migration Assistant. Needs a size and free-space check first. Overlaps the backup tool (GRND-0028).
  **Layman:** Moves your documents and photos with the rest of your setup.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: carry.

- 💭 [GRND-0239] **Carry Wi-Fi networks and their passwords.**
  Seen in Windows Backup and macOS Migration Assistant. The connection files are root-only, so saving needs the password, and the file should be locked first.
  **Layman:** The new install joins your Wi-Fi without typing the password again.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: carry.

- 💭 [GRND-0240] **Carry the desktop look: wallpaper, theme, icons, shortcuts and panel layout.**
  Seen in SaveDesktop and Konsave. First check how much the settings scan (GRND-0073) already carries.
  **Layman:** The new install looks and behaves like the old one.
  Kind: investigate.
  Source: research-2026-12-23.
  Lanes: carry.

- 💭 [GRND-0241] **Move a setup straight from the old computer to the new one over the home network.**
  Seen in macOS Migration Assistant and Microsoft PC transfer (now withdrawn).
  **Layman:** No file or USB stick needed: the two computers pair with a code.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: carry.

- 💭 [GRND-0242] **Bring things over from Windows: browser bookmarks, documents, wallpaper and Wi-Fi.**
  Seen in macOS Migration Assistant (from a Windows PC) and Zorin OS.
  **Layman:** Helps people leaving Windows keep their things.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: carry.

- 📋 [GRND-0243] **Compare this computer with a saved setup, and list only what is missing.**
  Seen in WinGet configure "test" and Homebrew "brew bundle check".
  **Layman:** Shows what a saved setup would still add, without changing anything.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: carry, gui.

- 📋 [GRND-0244] **Quick choices on the setup pages: Recommended, Everything, and Clear all.**
  Seen in Chris Titus WinUtil (Standard, Minimal, Clear), O&O ShutUp10 (apply all recommended) and Win11Debloat (Default Mode).
  **Layman:** One click picks a sensible set of choices, instead of going row by row.
  Kind: ux.
  Source: research-2026-12-23.
  Lanes: gui.

- 💭 [GRND-0245] **After big updates, notice settings that have gone back and offer to apply them again.**
  Seen in O&O ShutUp10 (reverted settings show red after an update) and Linux Mint Welcome (open at login).
  **Layman:** Tells you when an update has undone something Groundwork set up.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: items.

- 📋 [GRND-0246] **Item group: easier to see and hear — bigger text, high contrast, screen magnifier and screen reader for the whole desktop.**
  Seen in macOS Setup Assistant and Pop!_OS initial setup (accessibility offered before anything else). Groundwork already has its own themes and text size; these are system settings. Offer them on the first page.
  **Layman:** Makes the whole computer easier to use for people who see poorly.
  Kind: accessibility.
  Source: research-2026-12-23.
  Lanes: items, gui.

- 📋 [GRND-0247] **GitHub job: set the name and email that Git puts on your changes.**
  Seen in Strap (Git name, email and GitHub access set up).
  **Layman:** Your copied projects are ready to work on straight away.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: github.

- 💭 [GRND-0248] **Report whether the disk is encrypted and the screen locks.**
  Seen in Strap. Report only: encryption is chosen at install time.
  **Layman:** Tells you whether a lost or stolen computer would expose your files.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: items.

- 💭 [GRND-0249] **Item: Cockpit, the web admin page that replaces YaST on Leap 16.**
  openSUSE Leap 16.0 release notes; Bazzite offers "Enable Cockpit".
  **Layman:** Offers the tool Leap 16 uses to manage the system in a browser.
  Kind: feature.
  Source: research-2026-12-23.
  Lanes: items.

- 📋 [GRND-0250] **End of a run: list what was done, already done, skipped and failed, why, with "try again" and "restart now" buttons.**
  Today the run page ends with one count line ("Finished, but 2 items could not be completed") and per-row words. Seen in WinGet (failures left for the user to find, which shows the need), UniGetUI, GNOME Initial Setup (summary page), Microsoft PC transfer (summary at the end).
  **Layman:** When it finishes you see in plain words what worked, what did not, and what to do next.
  Kind: ux.
  Source: research-2026-12-23.
  Lanes: gui.

- 📋 [GRND-0251] **Review page: say which choices will need a restart or sign-out.**
  Seen in Chris Titus WinUtil (warns some tweaks need sign-out or reboot). GRND-0048 says so only after updates.
  **Layman:** You know before starting whether you will need to restart.
  Kind: ux.
  Source: research-2026-12-23.
  Lanes: gui.

- 📋 [GRND-0252] **Fold away items that are already done, with a switch to show them.**
  Seen in Linux Mint Welcome (done or unsuitable steps are hidden). S1 still holds: done items keep reading "already done" when shown.
  **Layman:** Shorter lists: you see only what still needs doing.
  Kind: ux.
  Source: research-2026-12-23.
  Lanes: gui.

- 📋 [GRND-0253] **Show where you are: a step trail across the top, such as Choose, Review, Apply.**
  Seen in the planned Ubuntu welcome redesign (breadcrumb trail) and macOS Setup Assistant.
  **Layman:** You always know how many steps are left.
  Kind: ux.
  Source: research-2026-12-23.
  Lanes: gui.

- 📋 [GRND-0254] **Before restoring a saved setup: preview what will be added and skipped, and check there is enough free space.**
  Seen in PCmover (summary report of what will and will not transfer), chezmoi (dry run) and Microsoft PC transfer (warns when the new disk is too small).
  **Layman:** No surprises: you see what restoring will do before it starts.
  Kind: ux.
  Source: research-2026-12-23.
  Lanes: carry.

- 💭 [GRND-0255] **Restoring and copying projects: show how much is done and the time left, and pick up again after an interruption.**
  Seen in Microsoft PC transfer ("89 GB of 118 GB transferred and 15 minutes remaining", resumes after interruption).
  **Layman:** Long copies show real progress and survive a dropped connection.
  Kind: ux.
  Source: research-2026-12-23.
  Lanes: carry, github.

- 📋 [GRND-0256] **First page: when a saved setup file is on a plugged-in USB stick, offer to start from it.**
  Like Windows Backup and macOS Setup Assistant, which offer the restore during setup.
  **Layman:** Restoring after a reinstall starts with one click.
  Kind: ux.
  Source: suggestion-2026-12-23.
  Lanes: gui, carry.

- 📋 [GRND-0257] **Item: printer and scanner drivers, offered where one is connected.**
  No item covers drivers today (HP, Epson and Brother packages, scanner support). Carry already moves printer settings.
  **Layman:** Gets printers and scanners working without hunting for drivers.
  Kind: feature.
  Source: suggestion-2026-12-23.
  Lanes: items.

- 📋 [GRND-0258] **Item: automatic updates for Flathub apps, and on Leap security fixes.**
  Linux Mint has automatic updates off until switched on. Not for the whole Tumbleweed system, where a full update should be watched.
  **Layman:** Keeps apps and security fixes up to date without you remembering.
  Kind: feature.
  Source: suggestion-2026-12-23.
  Lanes: items.

- 💭 [GRND-0259] **Backup tool: set a schedule and a destination drive, not only install it.**
  GRND-0028 installs Deja Dup only. Seen in Deja Dup and Pika Backup (schedules, keep-for rules).
  **Layman:** Your files are backed up regularly without setting it up yourself.
  Kind: feature.
  Source: suggestion-2026-12-23.
  Lanes: items.

- 📋 [GRND-0260] **Bring the commit hooks up to the skeleton's current copies.**
  claude-config (2026-12-24): .githooks/commit-msg lacks 6 fixes and pre-commit 4 against ~/.claude/skeleton/files/.githooks/. Take the current files, put the project's own lines back, keep its own fixes for the same faults, and re-run ~/.claude/tools/align-report on the project.
  **Layman:** Brings the project's commit checks up to date with the shared template.
  Kind: chore.
  Source: claude-config-2026-12-24.
