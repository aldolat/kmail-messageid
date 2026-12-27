# Message-ID Tools for KMail

If you spend your day in your inbox, with thousands of messages piling up, you
know how hard it can be to find *that one* email again: the one with the quote,
the contract, the instructions you need right now. Searching by sender, subject
or keywords works, but it often returns dozens of results, and you still have to
look for the right one.

Every email has a unique identifier, its **Message-ID**. This plugin lets you
copy it with one click and save it wherever you keep track of your work: a task
in your task manager, a note, a calendar event, a spreadsheet. When you need
that email again, copy the Message-ID back and press one button: KMail jumps
straight to the folder containing the message and selects it, in an instant.

Once enabled, the plugin does just two things:

1. **Copy Message-ID**: copies the Message-ID of the selected message to the
   clipboard.
2. **Find by Message-ID**: reads the Message-ID from the clipboard, finds the
   message, opens its folder and selects it in the message list.

It works in KMail and in KMail inside Kontact.

## Contents

- [Installation](#installation)
  - [From source (any distribution)](#from-source-any-distribution)
  - [Arch Linux](#arch-linux)
- [Usage](#usage)
  - [Enabling the plugin](#enabling-the-plugin)
  - [Copy Message-ID](#copy-message-id)
  - [Copying with or without the mid: prefix](#copying-with-or-without-the-mid-prefix)
  - [Find by Message-ID](#find-by-message-id)
  - [Opening mid: links](#opening-mid-links)
  - [Adding the buttons to the toolbar](#adding-the-buttons-to-the-toolbar)
  - [Changing the keyboard shortcut](#changing-the-keyboard-shortcut)
- [Search behaviour](#search-behaviour)
- [Uninstallation](#uninstallation)
  - [Before uninstalling](#before-uninstalling)
  - [Removing the files](#removing-the-files)
  - [Cleaning up the configuration](#cleaning-up-the-configuration)
- [Translations](#translations)
- [Diagnostics](#diagnostics)
- [How this plugin was made](#how-this-plugin-was-made)
- [License](#license)

## Installation

The plugin is built against the KDE PIM libraries (KMail 26.08 or later).

> [!IMPORTANT]
> **Rebuild after every KMail / KDE PIM update.** The KDE PIM plugin interface
> is not stable between versions: if the plugin was built for an older version,
> KMail silently ignores it.

### From source (any distribution)

Build requirements:

- a C++ compiler with C++20 support (GCC or Clang) and `make`;
- CMake 3.22 or later;
- Extra CMake Modules (ECM) 6.10 or later;
- gettext, to build the translations;
- Qt 6.7 or later: Core, Gui, Widgets, DBus;
- KDE Frameworks 6.10 or later: Config, CoreAddons, I18n, XmlGui,
  WidgetsAddons, Mime (KMime);
- KDE PIM 26.08 or later: Akonadi, AkonadiMime, PimCommon, MessageList and
  MessageViewer (the last two are part of messagelib).

The development packages providing them are:

- Debian:
  ```sh
  sudo apt install build-essential cmake extra-cmake-modules gettext \
      qt6-base-dev libkf6config-dev libkf6coreaddons-dev libkf6i18n-dev \
      libkf6xmlgui-dev libkf6widgetsaddons-dev libkf6mime-dev libakonadi-dev \
      libakonadimime-dev libpimcommon-dev messagelib-dev
  ```
- Fedora:
  ```sh
  sudo dnf install gcc-c++ make cmake extra-cmake-modules gettext \
      qt6-qtbase-devel kf6-kconfig-devel kf6-kcoreaddons-devel \
      kf6-ki18n-devel kf6-kxmlgui-devel kf6-kwidgetsaddons-devel kf6-kmime-devel \
      akonadi-server-devel akonadi-mime-devel pimcommon-devel messagelib-devel
  ```

Your distribution must ship KDE PIM 26.08 or later.

Then build and install. Run these commands from the root of the source tree
(the folder containing `README.md`), not from `src/`:

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

Then **restart KMail or Kontact**, so that it finds the new plugin, and enable
it (see [Enabling the plugin](#enabling-the-plugin)). Make sure KMail has really
quit (*File → Quit*, or Ctrl+Q): closing the window may leave it running in the
system tray.

### Arch Linux

#### From the AUR

The plugin is available in the AUR as
[kmail-messageid](https://aur.archlinux.org/packages/kmail-messageid). Install
it with an AUR helper, for example `paru`:

```sh
paru -S kmail-messageid
```

or without a helper (`base-devel` and `git` must already be installed):

```sh
git clone https://aur.archlinux.org/kmail-messageid.git
cd kmail-messageid
makepkg -si
```

Then restart KMail or Kontact and enable the plugin, as described above.

If KMail no longer loads the plugin after a KMail / KDE PIM update and no
updated package is available yet, build it again with
`paru -S --rebuild kmail-messageid`, or with `makepkg -sif` in the cloned
folder.

#### From this repository

A `PKGBUILD` that builds the local source tree is also provided, for example to
try changes that have not been released yet.

Build requirements:

- `base-devel` (provides `makepkg`, the compiler and `make`): it must already be
  installed, `makepkg -s` does not install it;
- build-only dependencies, installed automatically by `makepkg -s`: `cmake`,
  `extra-cmake-modules`, `gettext`;
- dependencies needed both to build and to run the plugin, also installed by
  `makepkg -s`: `kmail`, `messagelib`, `pimcommon`, `akonadi`, `akonadi-mime`,
  `kmime`, `ki18n`, `kxmlgui`, `kwidgetsaddons`, `kcoreaddons`, `kconfig`,
  `qt6-base`, `glibc`, `libstdc++`, `libgcc`.

To build and install, from the root of the source tree:

```sh
cd packaging/arch
makepkg -si
```

`-s` installs the missing build dependencies  
`-i` installs the package.

You can also add:  
`-c` to remove the build files afterwards  
`-f` to build again a version that was already built (for example after a KMail
/ KDE PIM update).

Then restart KMail or Kontact and enable the plugin, as described above.

`makepkg` also builds a second package, `kmail-messageid-debug`, which contains
only the debug symbols: it is not needed to use the plugin and is useful only to
analyse a crash (see [Diagnostics](#diagnostics)). With `-i` both packages are
installed. If you don't want the debug package, either install only the main
one:

```sh
makepkg -s
sudo pacman -U kmail-messageid-<version>-x86_64.pkg.tar.zst
```

or remove it afterwards with `sudo pacman -R kmail-messageid-debug`.

To uninstall, see [Uninstallation](#uninstallation).

## Usage

### Enabling the plugin

The plugin is **disabled after installation**. To enable it:

1. Open *Settings → Configure KMail… → Plugins*.
2. In the *Tools Plugins* group, check *Message-ID Tools for KMail*.
3. Click *OK*, then **restart KMail or Kontact** (*File → Quit*, or Ctrl+Q, and
   start it again).

The restart is needed because KMail creates the commands of its plugins only at
startup. For the same reason, after disabling the plugin its commands disappear
only after a restart.

### Copy Message-ID

Available in:

- the context menu of the **message list** (right click on a message);
- the context menu of the **message itself**, both in the reading pane and in
  the separate reader window opened by double-clicking a message;
- the **Message** menu, in the main window and in the separate reader window;
- the keyboard shortcut **Ctrl+Alt+K**, in the main window and in the separate
  reader window;
- the **toolbar** button, if
  [added manually](#adding-the-buttons-to-the-toolbar).

In the context menus the entry appears right after *Save As…*, below a
separator. It does not appear in the context menus of links, images or selected
text.

### Copying with or without the mid: prefix

By default the Message-ID is copied with the `mid:` prefix, for example
`mid:id@host`: this is the standard form for links to messages
([RFC 2392](https://www.rfc-editor.org/rfc/rfc2392)). To copy the bare
Message-ID (`id@host`) instead:

1. Open *Settings → Configure KMail… → Plugins*.
2. Select *Message-ID Tools for KMail* and click the configure button.
3. Uncheck *Copy the Message-ID with the "mid:" prefix* and click *OK*.

The change takes effect immediately, without restarting KMail. *Find by
Message-ID* accepts both forms.

### Find by Message-ID

Available in:

- the **Tools** menu, at the bottom of the list;
- the keyboard shortcut **Ctrl+Alt+M**;
- the **toolbar** button, if
  [added manually](#adding-the-buttons-to-the-toolbar).

If the clipboard does not contain a valid Message-ID, a small dialog asks you to
type or paste it.

### Opening mid: links

The plugin also registers itself as the handler of `mid:` links: clicking one
in another application opens the message in KMail, as *Find by Message-ID* does.
If KMail is not running, Kontact is started (or KMail, if Kontact is not
installed). The plugin must be [enabled](#enabling-the-plugin).

Each application decides whether to show `mid:` as a link. In applications that
support Markdown, such as Obsidian, write a link and paste the copied text
between the parentheses:

```markdown
[Quote from the plumber](mid:id@host)
```

You can test it from a terminal with `xdg-open "mid:id@host"`. If another
program opens these links, choose *Message-ID Tools for KMail* for
`x-scheme-handler/mid`:

```sh
xdg-mime default io.github.aldolat.kmail_messageid.desktop x-scheme-handler/mid
```

### Adding the buttons to the toolbar

The plugin does not add toolbar buttons by itself, so you can put them where you
like:

1. Open *Settings → Configure Toolbars…*.
2. Make sure the main toolbar (`<kmmainwin>`) is selected in the list at the top.
3. In the list of available actions, search for *Find by Message-ID* and *Copy
   Message-ID* and move them to the toolbar with the arrow button (or drag
   them), in the position you prefer. You can also add separators around them.
4. Click *OK*.

They can be moved or removed later in the same way. In Kontact, do this while
the Mail component is active.

The separate reader window has its own toolbar: to add *Copy Message-ID* there,
use *Settings → Configure Toolbars…* in that window.

### Changing the keyboard shortcut

Open *Settings → Configure Keyboard Shortcuts…*, search for "Message-ID" and
assign the shortcuts you prefer to *Find by Message-ID* and *Copy Message-ID*.

## Search behaviour

- It accepts `id@host`, `<id@host>`, `Message-ID: <id@host>`,
  `mid:id%40host` and `mailto:id@host` (some applications, such as to-do list
  managers, turn a pasted Message-ID into an e-mail link); if the clipboard
  contains several lines, the first non-empty one is used.
- If the clipboard does not contain a valid Message-ID, it asks you to enter
  one.
- It first uses the Akonadi search index (instant); if indexing is disabled or
  incomplete, it scans the headers of all folders (this can take a few seconds).
- If the same message is in several folders, it prefers the copy that is not in
  the Trash.
- If the message is hidden by the quick search filter, it is selected anyway:
  it does not appear in the list, but it is shown in the reading pane, if
  enabled.
- If it cannot select the message in the list within 30 seconds (for example
  because the folder cannot be opened), it opens it in a separate window.

## Uninstallation

### Before uninstalling

If you added *Find by Message-ID* or *Copy Message-ID* to a toolbar, remove
them first with *Settings → Configure Toolbars…* (see
[Adding the buttons to the toolbar](#adding-the-buttons-to-the-toolbar)): once
the plugin is uninstalled, they no longer appear in that dialog, so they cannot
be removed from there.

### Removing the files

- **Arch Linux**:
  ```sh
  sudo pacman -R kmail-messageid
  ```
  Add `kmail-messageid-debug` to the command if the debug package is installed.
- **From source**: CMake has no uninstall command, but it records the installed
  files in `install_manifest.txt`, in the build directory. From the source
  directory, after building and installing as described in
  [From source](#from-source-any-distribution):
  ```sh
  xargs -d '\n' sudo rm -v < build/install_manifest.txt
  ```
  If the build directory is gone, delete the files by hand: the plugin
  `kmail_messageidplugin.so`, in the `pim6/kmail/mainview` folder of the Qt 6
  plugins (for example `/usr/lib/qt6/plugins/pim6/kmail/mainview/` on Arch and
  Fedora, `/usr/lib/x86_64-linux-gnu/qt6/plugins/pim6/kmail/mainview/` on
  Debian), the link handler `/usr/bin/kmail-messageid-open` with
  `/usr/share/applications/io.github.aldolat.kmail_messageid.desktop`, and the
  translations `/usr/share/locale/<language>/LC_MESSAGES/kmail_messageid.mo`.

Then **restart KMail or Kontact** (*File → Quit*, or Ctrl+Q, and start it
again).

### Cleaning up the configuration

The plugin stores its only setting in `~/.config/kmail_messageidrc`, which
exists only if you changed it. KMail also keeps a few references to the plugin.
They are all harmless once the plugin is uninstalled. To remove them anyway, quit KMail or Kontact first (otherwise it may write them
back on exit), then:

- `~/.config/kmail_messageidrc`: delete the file.
- `~/.config/pimpluginsrc`: in the `[GenericPlugin-kmail]` group, remove
  `kmail_messageidplugin` from the `kmailPluginEnabled` line (or from
  `kmailPluginDisabled`, if you disabled the plugin), keeping the other names
  in the list. If it was the only name, remove the whole line. The line exists
  only if the plugin was ever enabled or disabled in the settings.
- `~/.local/share/kxmlgui5/kmail2/kmmainwin.rc` (KMail) and
  `~/.local/share/kxmlgui5/kmail2/kmail_part.rc` (Kontact): remove the lines
  containing `kmail_copy_message_id` or `kmail_find_message_by_id`. They exist
  only if you changed the plugin's keyboard shortcuts or added its buttons to a
  toolbar. Do not delete these files: they also hold your other toolbar and
  shortcut customizations.

## Translations

The plugin is translated with gettext. The template with all the strings is
`po/kmail_messageid.pot`; each language has its own
`po/<language>/kmail_messageid.po`.

Translations are welcome! To add a language:

1. Fork the repository.
2. Copy the template into the folder of your language, with exactly this file
   name:
   ```sh
   mkdir -p po/de
   cp po/kmail_messageid.pot po/de/kmail_messageid.po
   ```
   Use the plain language code (`de`, `fr`, `es`…); add the region only for
   variants (`pt_BR`, `zh_TW`…).
3. Translate the file with an editor such as
   [Lokalize](https://apps.kde.org/lokalize/) or [Poedit](https://poedit.net/),
   which also fill in the header (language, plural forms, `Last-Translator`).
   Keep placeholders such as `%1` and tags such as `<b>` unchanged.
4. Open a pull request containing only `po/<language>/kmail_messageid.po` or, if
   you don't use git, open an issue and attach the `.po` file.

To correct or complete an existing translation, edit its `.po` file and open a
pull request. If you don't use git, open an issue and attach the `.po` file.

You **don't need to build the plugin**, nor to update the template yourself.
The template in the repository is always up to date, so starting from it is
enough; when the texts in the code change, the maintainer regenerates the
template and realigns all `.po` files.

## Diagnostics

The plugin can write detailed messages about what it is doing: which message it
found and in which folder, when it opens the folder and selects the message, and
so on. They are **disabled by default** and are useful only when something does
not work as expected, for example a message that is not found or not selected,
or when reporting a bug.

To enable them, quit KMail or Kontact completely (*File → Quit*), then start it
from a terminal:

```sh
QT_LOGGING_RULES="org.kde.pim.kmail.messageid.debug=true" kontact
```

(use `kmail` instead of `kontact` if you run KMail on its own). Repeat the
operation that does not work: the messages appear in the terminal, with lines
such as `Indexed search returned 1 candidates` or `Locating item … in folder …`.
Include them when you open an issue.

If KMail was started without a terminal, the messages go to the systemd journal
instead:

```sh
journalctl --user -b _COMM=kontact
```

Warnings (for example a failed search) are always written, even without enabling
diagnostics.

If KMail crashes, `coredumpctl list kontact` (or `kmail`) shows the recorded
crashes and `coredumpctl info <PID>` shows the stack trace to attach to the bug
report.

On Arch Linux, for a more readable stack trace (function names and line numbers
of the plugin instead of bare addresses such as `kmail_messageidplugin.so +
0xe1d3`):

1. Install the `kmail-messageid-debug` package **of the same version** as the
   installed plugin (both are built by the same `makepkg` run). Debug symbols
   from a different build do not match and are useless.
2. Reproduce the crash.
3. Find it with `coredumpctl list kontact` (or `kmail`): the last line is the
   most recent crash; note its PID.
4. Save the stack trace to a file:
   ```sh
   coredumpctl info <PID> > crash.txt
   ```
5. Attach `crash.txt` to the issue, together with what you were doing and your
   KMail version. Read it first: it may contain personal data.

If the KDE crash handler (DrKonqi) appears and the stack trace mentions
`kmail_messageidplugin`, report the crash here, not on bugs.kde.org.

If you built the plugin from source with CMake, you get the same result by
building it again with `-DCMAKE_BUILD_TYPE=RelWithDebInfo` instead of `Release`:
the debug symbols are then included in the plugin itself. Install it again,
restart KMail or Kontact, then reproduce the crash.

## How this plugin was made

This plugin was developed with the help of an AI assistant (Claude, by
Anthropic). I defined what the plugin should do and how it should behave,
made the design decisions, tested every version in my own KMail and reviewed
the result; Claude wrote most of the code and the documentation under my
direction.

## License

GPL-2.0-or-later: GNU General Public License, version 2 or (at your option) any
later version. See [`LICENSE`](LICENSE) for the full text.
