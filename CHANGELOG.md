# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/).

Versions up to 1.5.1 are described in the
[GitHub releases](https://github.com/RangelReale/ecapplog/releases).

## [1.5.3] - 2026-12-20

### Changed

- The Mac package is now built for macOS 15 (Sequoia) or later. The libraries in the 1.5.1 package were built for macOS 26.
- On the Mac, the app is now named ECAppLog instead of ecapplog in the Finder, the Dock and the Applications folder.

## [1.5.2] - 2026-12-20

### Fixed

- The Windows installer now includes the Visual C++ runtime, so ECAppLog starts on PCs that do not have it installed.
