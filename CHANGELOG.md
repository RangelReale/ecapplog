# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/).

Versions up to 1.5.1 are described in the
[GitHub releases](https://github.com/RangelReale/ecapplog/releases).

## [1.7.0] - 2026-12-20

### Added

- ECAppLog can tell you when a newer version is out. `Check for updates...` asks at once, and `Check for updates automatically` asks once a day and is off until you turn it on. Both are in the `Help` menu, or on the Mac in the `ECAppLog` menu. Nothing is downloaded by itself.

## [1.6.0] - 2026-12-20

### Added

- The Mac package now runs on Intel Macs too, and on macOS 13 (Ventura) or later.
- On the Mac, a toolbar in the title bar holds grouping, new window, new filter, Find, highlight, pause and clear.
- Dark mode: on Windows, ECAppLog now follows the system's light or dark mode, and log colors that would be hard to read on a dark background are lightened.

### Changed

- On the Mac, ECAppLog now has the native look, with flat tabs, and starts with the system's font size instead of 16 points. A size picked in `View -> Font size` is kept.
- On the Mac, a dialog stays on top of its window, so another app's window cannot come between them.
- ECAppLog now uses Qt 6.

### Removed

- Windows versions before Windows 10 version 1809 are no longer supported.

### Fixed

- Updating with the Windows installer now removes the files of the installed version first, instead of leaving unused ones behind.

## [1.5.3] - 2026-12-20

### Changed

- The Mac package is now built for macOS 15 (Sequoia) or later. The libraries in the 1.5.1 package were built for macOS 26.
- On the Mac, the app is now named ECAppLog instead of ecapplog in the Finder, the Dock and the Applications folder.

## [1.5.2] - 2026-12-20

### Fixed

- The Windows installer now includes the Visual C++ runtime, so ECAppLog starts on PCs that do not have it installed.
