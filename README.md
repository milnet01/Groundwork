# Groundwork

> Sets up a fresh openSUSE install in one window, for anyone who would
> rather not paste commands from forum posts.

Groundwork lists what a new install usually lacks: media codecs,
Flathub, graphics drivers, better fonts and more. Each item has a
toggle, a plain explanation and a status. Every item checks itself
first, so running it again is safe. It works on Tumbleweed, Slowroll
and Leap 16 or later.

The media codecs item adds the Packman software source and switches
the system's media programs to Packman's builds.

Groundwork has no undo. Switching an item off later only stops it
being applied; it does not reverse what an earlier run did.

It can also save this computer's setup to one file: the programs you
asked for, the software sources you added, and your settings app by
app. It can also save your firewall rules, printers, extra drives and
shared folders, and asks for your password if the firewall or printers
are switched on. Settings that hold saved passwords or keys start
switched off. On a new install, it can start from that file and put it
all back. Keep the file off the drive you are about to reinstall, on a
USB stick for example: the install erases that drive.

It can prepare a drive before you install openSUSE. It suggests a
layout for a whole drive, or for the free space beside Windows, or lets
you build your own. Nothing is written until you confirm. It runs from
an openSUSE system it supports, a live USB stick included.

It can copy your GitHub projects too. Sign in to GitHub once, choose
which projects to keep, and choose a folder. It never sees your password
or your sign-in token.

## Status

Released. What each version added is in [CHANGELOG.md](CHANGELOG.md).
Translations are drafts until a fluent speaker checks them.

## Install

There are two ways. The openSUSE package adds Groundwork to the
application menu and is updated with the rest of the system. The
AppImage is one file that runs without installing; download it again
to update it. Both are for 64-bit Intel and AMD processors (x86_64)
only.

### openSUSE package

Add the repository for your system, then install. On Tumbleweed:

```bash
sudo zypper addrepo https://download.opensuse.org/repositories/home:/milnet:/groundwork/openSUSE_Tumbleweed/home:milnet:groundwork.repo
sudo zypper install groundwork
```

On Slowroll, replace `openSUSE_Tumbleweed` with `openSUSE_Slowroll`.
On Leap 16.0, replace it with `openSUSE_Leap_16.0`.
There is no package for Leap 16.1 yet: use the AppImage there.
`zypper` asks you once to trust the repository's signing key.

### AppImage

Download `Groundwork-x86_64.AppImage` from the
[latest release](https://github.com/milnet01/Groundwork/releases/latest).
Open a terminal in the folder you saved it to, usually Downloads, and
type:

```bash
chmod +x Groundwork-x86_64.AppImage
./Groundwork-x86_64.AppImage
```

## Usage

```bash
groundwork                    # the setup window, in the system's language
groundwork --lang de          # the setup window, in German
groundwork --check            # list what is and is not set up; changes nothing
groundwork --version
```

With the AppImage, type `./Groundwork-x86_64.AppImage` in place of
`groundwork`, in the folder that holds it.

`--lang` takes a language code. These have translations: af, ar, de,
es, fr, he, hi, ja, ko, pt, xh, zh_CN, zh_TW and zu.

Start it as yourself, not as root. It asks for a password once, when it
applies your choices: the administrator's (root's) on Tumbleweed, your
own on Leap 16. The password box says whose it wants.

## Problems

Each run writes a log in `~/.local/state/groundwork`. Report a problem
on [GitHub](https://github.com/milnet01/Groundwork/issues), with the
log if you can.

## Documentation

| | |
|---|---|
| [ROADMAP.md](ROADMAP.md) | What is planned, in progress and shipped |
| [CHANGELOG.md](CHANGELOG.md) | What shipped, when |
| [docs/discovery.md](docs/discovery.md) | What this is for, and how we would know it works |
| [docs/design.md](docs/design.md) | The shape — the parts, and what may touch what |
| [docs/decisions/](docs/decisions/) | Why a close call went the way it did |
| [docs/specs/](docs/specs/) | The contract for one feature, where one was needed |

## License

[MIT](LICENSE).

Groundwork is an independent project, not an official openSUSE or SUSE
product, and is not endorsed by the openSUSE Project or SUSE.
