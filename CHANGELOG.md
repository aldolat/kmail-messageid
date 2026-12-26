# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [1.3.0] - 2026-12-26

### Added

- Clicking a `mid:` link ([RFC 2392](https://www.rfc-editor.org/rfc/rfc2392))
  in another application finds the message and selects it in KMail, starting
  Kontact (or KMail) if it is not running.
- Setting to choose whether *Copy Message-ID* copies the Message-ID with the
  `mid:` prefix (`mid:id@host`, the standard form for links to messages) or
  without it (*Settings → Configure KMail… → Plugins*).

### Changed

- *Copy Message-ID* now adds the `mid:` prefix by default. To get the bare
  Message-ID as before, uncheck the new setting.

## [1.2.0] - 2026-12-13

### Added

- *Find by Message-ID* also accepts a Message-ID preceded by `mailto:`, as
  given back by applications that turn a pasted Message-ID into an e-mail
  link.
- README: the build commands must be run from the root of the source tree,
  not from `src/`.

## [1.1.0] - 2026-11-30

### Added

- *Copy Message-ID* in the separate reader window (opened by double-clicking a
  message): in the *Message* menu, with the **Ctrl+Alt+K** keyboard shortcut,
  and as a toolbar button that can be added with *Settings → Configure
  Toolbars…* in that window. It was previously available there only in the
  context menu.

### Fixed

- The license header of the translation template (`po/kmail_messageid.pot`)
  still declared GPL-3.0-or-later.

## [1.0.1] - 2026-11-29

### Added

- README: uninstallation instructions (removing the files and cleaning up
  KMail's configuration).
- README: step-by-step instructions to collect a readable stack trace after a
  crash.

### Changed

- Relicensed from GPL-3.0-or-later to GPL-2.0-or-later, in line with the KDE
  Licensing Policy.

### Fixed

- README: when the found message is hidden by the quick search filter, it is
  selected and shown in the reading pane, not opened in a separate window as
  previously stated.

## [1.0.0] - 2026-11-28

### Added

- *Copy Message-ID*: copies the Message-ID of the selected messages to the
  clipboard, without the angle brackets. Available in the context menu of the
  message list, in the context menu of the message (reading pane and separate
  reader window), in the *Message* menu and with the **Ctrl+Alt+K** keyboard
  shortcut.
- *Find by Message-ID*: reads the Message-ID from the clipboard (or asks for it
  if the clipboard does not contain a valid one), finds the message, opens its
  folder and selects it in the message list. Available in the *Tools* menu and
  with the **Ctrl+Alt+M** keyboard shortcut.
- Search through the Akonadi search index, with a scan of the headers of all
  folders as a fallback; copies outside the Trash are preferred.
- Support for KMail and for KMail inside Kontact.
- Italian translation.
- PKGBUILD for Arch Linux.

[Unreleased]: https://github.com/aldolat/kmail-messageid/compare/v1.3.0...HEAD
[1.3.0]: https://github.com/aldolat/kmail-messageid/compare/v1.2.0...v1.3.0
[1.2.0]: https://github.com/aldolat/kmail-messageid/compare/v1.1.0...v1.2.0
[1.1.0]: https://github.com/aldolat/kmail-messageid/compare/v1.0.1...v1.1.0
[1.0.1]: https://github.com/aldolat/kmail-messageid/compare/v1.0.0...v1.0.1
[1.0.0]: https://github.com/aldolat/kmail-messageid/releases/tag/v1.0.0
