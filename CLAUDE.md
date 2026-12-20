# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

A networked logging GUI: a Qt 6 Widgets / C++20 desktop application that listens on TCP
`localhost:13991` and displays log entries pushed to it by other programs. Cross-platform
(Windows, macOS, Linux); macOS is the platform it is developed and released on here.

The wire protocol is length-prefixed binary frames with JSON payloads, documented in
`README.md` under Protocol. Docking is provided by Qt Advanced Docking System, fetched at
configure time via `FetchContent` (tag v5.1.1) — the first configure of a build tree needs
network access. The update check comes the same way, from
[personal-ai-shared](https://github.com/RangelReale/personal-ai-shared) (tag v0.3.0).

## Commands

| | Windows | macOS |
| --- | --- | --- |
| download Qt | `task qt` | `sh scripts/setup.sh` |
| build | `task build` | `cmake --build build-release --config Release` |
| run | `task run` | `open build-release/bin/Release/ECAppLog.app` |
| package | `task setup`, `task setup:verify` | `cd build-release && cpack -C Release` |

The presets in `CMakePresets.json` (`windows`, `windows-ninja`, `macos`, `macos-release`, `linux`) build into
`build/<preset>` against a Qt 6.10.3 that `scripts/setup.*` downloads into `$QT_ROOT` or `.qt/`. The
version is pinned in both scripts and in the presets; change the three together. CI uses the presets,
and `task` uses `windows`. Both macOS ones build for Apple Silicon and Intel; `macos` is unsigned, for
checking a change, and `macos-release` is what the release workflow packages.

## Build and run

```sh
cmake --build build-release --config Release  # builds build-release/bin/Release/ECAppLog.app
```

On Windows the tree is `build/windows/` instead and `Taskfile.yml` wraps this — `task build`,
`task run`, `task setup`. See *Packaging and release (Windows)* below.

`build-release` is the macOS tree for signed packages, made once with:

```sh
cmake --preset macos-release -B build-release \
    -DECAPPLOG_MAC_SIGN_IDENTITY="Developer ID Application: ..." -DECAPPLOG_NOTARIZE=ON
```

A tree that was configured for Qt 5 cannot be reused, because CMake remembers the Qt it found: delete
it. The other `build*` directories are scratch and gitignored.

CMake options (`CMakeLists.txt` and `cmake/platform/macos/Options.cmake`): `ECAPPLOG_BUILD_INSTALLER`,
`ECAPPLOG_WITH_DEBUG_MENUS`, `ECAPPLOG_BUILD_CONSOLE_EXE`,
`ECAPPLOG_DISABLE_XCODE_CODESIGNING`, `ECAPPLOG_NOTARIZE`, `ECAPPLOG_MAC_SIGN_IDENTITY`,
`ECAPPLOG_NOTARY_PROFILE`.

The version number lives in exactly one place, `project(ECAppLog ... VERSION x.y.z)` at
`CMakeLists.txt:12`. The macOS bundle's `CFBundleShortVersionString` and `CFBundleVersion`
derive from `PROJECT_VERSION`.

**There are no tests, and no lint or format configuration.** Verification means building and
running the application — do not go looking for a test command. CI (`.github/workflows/ci.yml`)
only proves that every platform compiles and links: Linux on every pull request, Windows and macOS
on `master`, before a release, and on a pull request that changes their own files or carries the
label `ci:full`.

**Code only one platform compiles goes in a file of its own**, because that is how CI tells which
platforms a change affects: C++ in `src/platform/Platform_<platform>.cpp` behind `Platform.h`
(`Platform_other.cpp` is Windows and Linux), CMake in `cmake/platform/<platform>/`. Never an
`#ifdef Q_OS_*` in a shared file. A new file of that kind also goes on its line of `platforms` in
`ci.yml`.

To get log data in, either build with `-DECAPPLOG_WITH_DEBUG_MENUS=ON`, which adds
*Debug → Publish logs* (248 synthetic lines across three categories), or write a throwaway
TCP client: frames are `<quint8 cmd><quint32 size><payload>` big-endian, starting with a
banner (`cmd 99`, payload `ECAPPLOG <appname>`) and then one `cmd 0` frame of log JSON per
entry (`Server.cpp:105-174`).

### Icons

The source of truth is `scripts/icon/*.svg`; everything in `src/resources/` (`.icns`, `.ico`,
and the `ecapplog*.png` set) is generated output that happens to be committed, so a Windows or
Linux build never needs `iconutil` or `rsvg-convert`. After editing an SVG run
`scripts/generate-icons.sh` and commit what it changes — nothing in the build regenerates them.

There are **three optical sizes**, and this is the part that is easy to undo by accident:

| master | used at | drawing |
| --- | --- | --- |
| `ecapplog-tiny.svg` | below 24px | tile, band, one line either side — **no word** |
| `ecapplog-small.svg` | 24–48px | tile, wide band, LOG at cap height 280 |
| `ecapplog.svg` | 64px and up | the full design, LOG at cap height 145 |

Both switches are measurements, not round numbers. Cap height over the 1024 grid, in device
pixels:

| | 16px | 24px | 32px | 48px | 64px |
| --- | --- | --- | --- | --- | --- |
| small (280) | 4.4 | **6.6** | 8.8 | 13.1 | — |
| full (145) | 2.3 | 3.4 | 4.5 | **6.8** | 9.1 |

The full master is only clean from 64px, and 6.8px at 48 is the floor it establishes for "soft but
readable". The small master hits that same floor at 24px, which is where the lower switch goes.
Nothing reaches it at 16px at any cap height, which is why the tiny master exists and is the only
one without a word.

**The upper switch is 64, not 48** — the counter-intuitive half. Handing 48px to the full master
takes the cap from 13.1px down to 6.8px, so the word would get *harder* to read as the icon got
bigger. 64 is also where the `.icns` switches anyway, since `icon_32x32@2x` is its first 64px slot,
so the two files agree at every size they share.

On iconset names: they are *point* sizes, so read the pixel count off the `@2x`. `icon_32x32` is 32
pixels and takes the small master, while `icon_32x32@2x` is the same 32 points at twice the density
— 64 pixels — and takes the full one. Two entries of nominally the same size legitimately show
different artwork.

The tiny master's **gaps are load-bearing**: at 16px one device pixel is 64 grid units, so its
lines sit right out at the edges to leave ~124-unit gaps. Reusing the large master's tighter
spacing renders as a single green blob. Don't close them up to make that file look better at
512 — nothing renders it at 512.

The small master's **band is deliberately not run out to the tile edge.** The identity of the large
master is a dark band on a pale tile; a band much bigger than 920x380 inverts that, the mint stops
being the ground, and the icon reads as a dark tile — a different mark at a glance even with an
identical palette.

The `ecapplog-macos*.svg` files only add Apple's inset (824-in-1024 with a drop shadow for the full
master, a tighter 880 and no shadow for the two small ones) around the three masters, because the
Dock expects that margin and the other platforms expect full-bleed.

**Why the `.ico` carries ten sizes and everything else carries six or ten slots.** Windows asks for
more sizes than any other platform: 16 and 20 (Explorer list and details views), 24 (taskbar at
100%), 32 (Alt-Tab, title bar), 40 (32 at 125% scaling), 48 (Explorer medium, desktop at 100%), 64,
96 (128 at 75%), 128 and 256. A size with no entry is not skipped — Windows invents it by
downscaling the next entry up. 20, 40 and 96 exist *only* inside the `.ico`, so
`generate-icons.sh` renders them to a temp dir the way it renders the macOS iconset; they must not
reach the `.qrc` or the Linux hicolor loop, because 20 and 40 are not sizes `index.theme` declares
and a `hicolor/40x40/apps` directory is never searched. The six committed PNGs are passed through
untouched, so their `.ico` frames stay byte-identical to the files on disk — which makes verifying
the container a hash comparison.

**This is the bug that produced the three-master split.** The icon was reported as "different
artwork" on Windows while being correct on macOS, and nothing was stale — the `.ico` and the `.icns`
agreed at every size they shared. The two platforms simply ask for different sizes. macOS shows you
the Dock at 128px and up, which always carried the wordmark; Windows shows you the taskbar and title
bar at 16–32px, which never did, because the old small master solved illegibility by deleting the
subject. The fix was the standard one for an optical size — simplify by *enlarging*, not by
removing. If you ever find yourself about to drop an element to make a small size legible, enlarge
it instead and drop its neighbours.

`QApplication::setWindowIcon(appIcon())` in `src/platform/Platform_other.cpp` is the only place a window icon is set —
`AppIcon.h` builds a multi-resolution `QIcon` from the resource, and `QWidget::windowIcon()`
falls back to the application icon, so floated log views and dialogs inherit it.

**`Platform_macos.cpp` leaves that call out, and adding it visibly breaks the Dock.** Qt maps
`setWindowIcon` onto `NSApplication`'s `applicationIconImage`, so on macOS it replaces the
bundle's `.icns` with the full-bleed resource artwork — which has no 824-in-1024 margin, and
renders ecapplog noticeably larger than every icon beside it. macOS takes its Dock and Finder
icon from the bundle and draws no window icon in title bars, so it wants none of this.

When checking an icon change on screen, remember macOS caches aggressively: the Dock will keep
showing the previous artwork until you `killall Dock`, and sometimes until the
`com.apple.dock.iconcache` under `/private/var/folders` is deleted as well. A stale Dock icon is
not evidence that the build is wrong — verify by extracting the `.icns` back out of the bundle
with `iconutil -c iconset`.

Windows caches harder and per-path: the shell will keep showing a previously *installed* build's
icon indefinitely, so a wrong icon on a machine that has ever had an older ECAppLog on it is not
evidence of anything. Flush with `ie4uinit.exe -show`; if that does not take, kill Explorer, delete
`%LocalAppData%\IconCache.db` and `%LocalAppData%\Microsoft\Windows\Explorer\iconcache_*.db`, then
restart it. Installing to a path that has never held ECAppLog sidesteps the whole problem.

Note also **which of the two Windows pipelines** you are looking at. Explorer, the desktop, pinned
shortcuts and the installer take the `.ico` compiled into the binary via `ecapplog.rc`; the running
app's title bar and Alt-Tab entry take the `QIcon` from `AppIcon.h` and the `.qrc` PNGs. One looking
right while the other looks wrong is the useful diagnostic, and it narrows the fix to one of them.

### A build-output gotcha

**After changing the version, rebuild before launching.** Reconfiguring regenerates
`Contents/Info.plist` *after* the bundle was signed, so `codesign --verify` reports
`invalid Info.plist` and macOS refuses to launch it with `Launchd job spawn failed`
(POSIX 163). `touch src/main.cpp && cmake --build build-release --config Release` forces the relink that
re-runs macdeployqt's signing step.

## Releasing

`/personal-rules:release` raises the version, merges the fragments of `changelog.d/` into
`CHANGELOG.md`, and pushes the tag. `.github/workflows/release.yml` then runs the full CI, builds
and verifies the Windows installer, builds, signs and notarizes the macOS DMG, and publishes the
GitHub release with both, and with the `update.json` that the update check reads. `gh workflow run
release.yml --ref <branch>` makes the packages as artifacts and publishes nothing; that DMG is
signed ad hoc and named `-unsigned`.

Two jobs make the DMG. `build-macos` uses the preset `macos-release` and holds no secrets. `sign-macos` gets the finished app and runs only `scripts/macos/*.sh`, **never anything the
build made**: it can read the secrets, and that is what keeps a bad dependency away from the
certificate. `check-bundle.sh` prints the oldest macOS that every piece was built for, which is what the
README can promise. The secrets live in the
GitHub environment `release`, which admits only `v*` tags:

| Secret | Holds |
| --- | --- |
| `MACOS_CERTIFICATE_P12` | the Developer ID Application certificate with its private key, a `.p12` in base64 |
| `MACOS_CERTIFICATE_PASSWORD` | the password of the `.p12` |
| `NOTARY_API_KEY` | the App Store Connect API key, the contents of the `.p8` |
| `NOTARY_API_KEY_ID` | the key's id |
| `NOTARY_API_ISSUER` | the key's issuer id |

A release without them fails instead of publishing a DMG that opens nowhere: add them and re-run the
failed jobs.

`master` takes changes only through pull requests, so the release scripts' own push of the branch
and tag is for a release made without the workflow.

## Packaging and release (macOS)

The release workflow does this; by hand it is for trying a package, or for a release whose workflow
cannot run.

```sh
cd build-release && cpack -C Release   # signed, notarized, stapled DMG
```

Notarization needs network access and the `ecapplog-notary` notarytool keychain profile, and
takes several minutes. For a local-only test image, `cpack -C Release -D CPACK_MAC_NOTARIZE=OFF` — that
DMG is deliberately rejected by the release gate below, because an un-notarized DMG installs
fine on the machine that built it and is blocked by Gatekeeper everywhere else.

```sh
scripts/release-mac.sh --build-dir build-release --version X.Y.Z --verify-only
```

Equivalent to `make release-check`: gates on `codesign --verify`, `xcrun stapler validate`,
and `spctl` reporting `source=Notarized Developer ID`. Drop `--verify-only` and it attaches the
DMG to the release of that tag. When there is no release yet, it
creates the annotated `vX.Y.Z` tag, pushes it, and opens a **draft** GitHub release with the
DMG attached (`--publish` skips the draft; `--notes-file` supplies release notes, which past
releases have used). Its confirmation prompt reads stdin, so from a non-interactive shell
pass `-y` or it aborts.

## Packaging and release (Windows)

`Taskfile.yml` at the root wraps the whole chain; `task --list` shows everything.

```sh
task setup                             # configure, build, cpack -> build/windows/ECAppLog-X.Y.Z-win64.exe
task setup:verify                      # payload + version gate, publishes nothing
task release                           # the above, then push, tag and draft a GitHub release
```

The Windows tree is `build/windows/`, a **multi-config** Visual Studio generator, so `--config
Release` on the build and `-C Release` on `cpack` are not optional: `install()` in
`cmake/platform/windows/Install.cmake` is `CONFIGURATIONS Release` and `DeployQt.cmake` installs the hardcoded
`deployqt_Release/`, so a Debug package builds without complaint and contains nothing. The
tasks always pass it.

`scripts/release-win.ps1` is the counterpart to `release-mac.sh`, and gates on something
different: not signing, but the payload being complete. An installer missing a `Qt6*.dll` or
`platforms\qwindows.dll` runs perfectly on the machine that built it, which has Qt on PATH,
and dies everywhere else with "no Qt platform plugin could be initialized". The Visual C++ runtime
DLLs are on the list for the same reason: every build machine has them in System32. It also checks
the version baked into the packaged exe, which silently drifted from the project version
once. It confirms on stdin, so `task release` passes `-Yes` and asks for confirmation itself.

**The built exe cannot be launched where it lands.** `windeployqt` stages the Qt runtime into
`build/windows/deployqt_Release/`, a sibling of `build/windows/bin/Release/`, and `platforms\qwindows.dll`
has to sit beside the exe — so `task run` copies the exe to the runtime, not the other way
round, and deletes the copy afterwards. That delete matters beyond tidiness: `DeployQt.cmake`
installs the *whole* of `deployqt_Release/` into the package's `bin`, so a leftover copy is a
second, possibly stale `ecapplog.exe` competing for the same name in the next installer.
`task setup` deletes one defensively in case `run` was killed.

One PowerShell trap the tasks work around: `-ErrorAction SilentlyContinue` hides the error
message but not the failure, so `powershell.exe` still exits 1 and Task stops. The deletes
use `if (Test-Path ...)` instead.

## Architecture

Three layers joined by Qt signals. Understanding how one log entry reaches one tab requires
all three.

**`Server`** (`Server.h/.cpp`) — a `QTcpServer`. One `ApplicationInfo` per connection, named
`<banner name>:<seq>` with the sequence appended per connection, so a reconnecting client
gets a distinct application tab. Frames are read inside a `QDataStream` transaction, so a
partial frame waits for more data instead of being misparsed. JSON is parsed off the GUI
thread (`ServerWorker` on `_workerthread`) and arrives back as `onJsonReceived`.

**`Data`** (`Data.h/.cpp`) — the model layer, no widgets. Owns
`Data_Application` → `Data_Category` → `LogModel`, and emits `newApplication`,
`newCategory`, `logAmount`, `logItemsPerSecond`, `newFilter` for `MainWindow` to turn into
widgets.

`Data::log` is the routing hub and the first thing to read. A single entry can land in
several categories: the one it was sent to, plus `ALL` when categories are being grouped,
plus `ERROR` when the priority is an error or warning, plus each of `extra_categories`, plus
one copy per matching filter. Things that are easy to get wrong there:

- A `logged` list guarantees each category takes a given entry at most once, however many
  rules name it.
- `Category::CAT_ALL` / `Category::CAT_ERROR` are in `Config.h` and must match the tab
  ordering rule in `MainWindow`. `"FILTER"`, `"ECAPPLOG"` and `"<unknown>"` are still bare
  literals. A blank category becomes `<unknown>` in `internalLog`.
- Grouping is the global *View → Group categories* setting **OR** a per-application flag.
- **Filters are a second routing layer, not a view filter.** A `Data_Filter` is a pseudo
  application named `FILTER<n>` that receives copies of matching entries; membership keys
  are `<appname-without-:seq>$$<category>`.
- **Entries are batched.** `Data_Category::addLog` holds items back unless more than 10 are
  queued or the rate is below 15/s, with a 1s timer (`checkExpiredLog`) flushing the rest.
  A newly created tab can therefore take up to a second to appear — that is not a bug.

**`MainWindow`** (`MainWindow.h/.cpp`, ~1200 lines and most of the UI) — mirrors `Data`'s
tree with `Main_Application` / `Main_Category` and one `QTreeView` per category. Menus are
built inline in the constructor; there are no `.ui` files anywhere.

The view is a `QTreeView` and not a `QListView` **because the user resizes the columns.**
`configureLogView` flattens it — `setRootIsDecorated(false)`, `setItemsExpandable(false)`,
`setIndentation(0)`, `setUniformRowHeights(true)` — so it looks and behaves like the list it
replaced, and what it adds is the `QHeaderView`. Sorting is off and the sections are not
clickable: the model is a stream in arrival order and has nothing else to sort by.

- Docking is `ads::CDockManager`, and log views can be floated out into genuine top-level
  windows. Two consequences: keyboard shortcuts must use `Qt::ApplicationShortcut` (helpers
  `setStandardShortcuts` and `setShortcut`), and anything that must touch *every* log view
  has to walk `_applicationlist` rather than the main window's children.
- Category tab order comes from `categoryRank()`: `ALL`, then `ERROR`, then other
  all-uppercase categories, then the rest. A new tab is inserted ahead of the first
  higher-ranked tab, with the rank read back from the tab text so tabs moved by hand survive.
- **Selection is `SelectRows`, so read `selectedRows()` and never `selectedIndexes()`** —
  there are six columns, and `selectedIndexes` returns one index per cell, which silently
  turns every copied or detailed entry into six copies of itself. For the same reason the
  find match has to spell out `QItemSelectionModel::Rows`: it goes round the view straight to
  the selection model (see the comment in `findInLogView` for why), and that is where a view
  would otherwise have added its own selection behaviour.
- `LogDelegate` paints **one cell** and does the `Highlight` word matching. The highlight
  background is decided from the whole entry (`rowMatchesHighlight` reads `MODELROLE_MESSAGE`
  and `MODELROLE_SOURCE`) rather than from the cell, so the band reads as one row; the bold
  runs are applied only to the message and source columns.
- **Nothing is cut to a length.** Because a column is resizable, how much of a field shows is
  the width the user gave it and nothing else: `oneLine` flattens a value to one row's worth
  (`simplified()` for the source, line breaks only for the message, so a program's own space
  alignment survives) and the elide is purely a pixel fit. There was a `SOURCE_MAX_CHARS 200`
  character cut here when the row was a single cell — don't reintroduce that shape of fix.
  Flatten in `oneLine` rather than passing draw flags down, so the elide, the highlight ranges,
  the tooltip test and `sizeHint` all measure the string that actually reaches the screen. **A
  multi-line value left unflattened does not overflow, it re-centres:** `drawText` lays the
  newline out as another line and `AlignVCenter` centres the block, so a three-line message
  draws its *middle* line in the row and clips the first and third away.
- **The elide has to measure the bold face** (`elideHighlighted`). `QFontMetrics::elidedText`
  measures everything plain, but `drawHighlighted` draws matched runs bold — so a line holding
  a highlight word used to come out wider than the budget it was elided to and got clipped
  mid-glyph past its own ellipsis. Exact answer needs a binary search over the prefix, bounded
  above by the plain fit; the no-match fast path is the common one and keeps it cheap.
- **Column widths belong to the header, not to `sizeHint`.** This is the part that used to be
  hard: the delegate drew all six fields into one cell at offsets it computed itself, picked
  the message column from the longest message the tab had ever held, and had to keep
  `sizeHint` in step with `paint` or the horizontal scrollbar stopped short of the text. None
  of that exists now — `applyLogColumns` sizes a new header itself and never asks the delegate,
  so `sizeHint`'s width is *only* double-click *resize to contents* (its height is the row
  height). That is why highlight-word changes are a plain `viewport()->update()`. It is capped
  at the window width, because without the old character cut the honest width of a cell holding
  a formatted payload is tens of thousands of pixels, and the saved layout would remember it.
- The layout is shared and persisted: `applyLogColumns` restores `log_columns` into every new
  view, `saveLogColumns` writes it back debounced behind a 500 ms timer because
  `sectionResized` fires once per pixel of a drag. A font-size change scales every section by
  the ratio of the point sizes — the widths are pixels, and the proportions are the user's.
- **First-run widths measure, then divide** (`applyLogColumns`): `TIME` and `PRIORITY` from the
  widest text they can hold, then `MESSAGE` and `SOURCE` split what is left of the *window*
  width 3:2. The view's own viewport is useless there — it is not in its dock yet, so it still
  holds a default size. Giving the two text columns a blind character count is what made the
  message column too wide: 80 characters of a 16pt font is ~720px, so the two of them asked for
  1440 of a 1280px window and the source started off screen behind a scrollbar.
- **A saved `log_columns` completely masks those defaults**, and you do not have to have dragged
  anything for one to exist — `refreshAltColumns` and `applyFont` both call `resizeSection`,
  which emits `sectionResized`, which saves. So when changing a starting width, verify with
  `defaults delete com.rangelreale.ECAppLog log_columns` first or you are testing nothing.
- **`APP` and `CATEGORY` are hidden until an entry carries them** (`refreshAltColumns`, driven
  by `LogModel::altColumnsChanged`). Applied *after* `applyLogColumns`, because
  `QHeaderView::saveState` records which sections were hidden and a layout captured from a
  plain category tab would otherwise keep them hidden in a filter tab that needs them.
- `LogModel` is a `QAbstractTableModel`; it inserts the newest entry at row 0. Only
  `Qt::DisplayRole` is column-aware — every `MODELROLE_*` describes the *entry*, so
  `index(row, 0)` still identifies one, which is what Find, *Copy source* and `DetailWindow`
  rely on. `MODELROLE_ROWTEXT` is the whole entry as one line, which `Qt::DisplayRole` used to
  be. Per-column alignment and the italic of the two alt fields come from the model's
  `Qt::TextAlignmentRole` and `Qt::FontRole`, which `QItemDelegate::setOptions` applies.

## Conventions

Tabs for indentation, brace on its own line, `_camelCase` members. Comments in this
codebase carry a lot of hard-won rationale — they explain *why*, often at length. Match that
density rather than narrating what a line does.

Menu text uses `&` mnemonics, so a literal `&` in dynamic text must be doubled (see
`refreshHighlightMenu`). Settings go through `QSettings` under `com.rangelreale.ECAppLog`,
and only `group_categories`, `font_size`, `log_columns` (the shared log column layout, as
`QHeaderView::saveState` writes it) and the three `update_*` keys of `UpdateNotifier` are persisted.

### The update check

`UpdateNotifier` tells the user of a newer release, from the `update.json` that `release.yml` attaches
(`update-manifest`). The rules are `shared::update_check`, whose contract and tests are in
personal-ai-shared; change them there. What is here is the settings and the notice.

**Automatic checks are off until the user turns them on** (*Check for updates automatically*, in the
Help menu, or on macOS the application menu). The library's own default is on, so `isEnabled()` has to
pass `false` for a key that was never saved. *Check for updates...* works either way, and is the only
check that reports a failure.

To see the notice without a release, set `ECAPPLOG_UPDATE_URL` to a manifest file with a higher version.
An https check needs Qt's TLS plugins, which nothing else here does, so both package checks look for them.

### The Mac layout

The windows look the way the author's other Qt apps do on a Mac: the native style with `AppStyle` on
top (flat tabs from the left, the current one in the accent colour), a `ToolBar` joined with the title
bar, category headings in a tint of the accent colour (`TintedLabel`), and modal dialogs attached to
their window (`AttachedDialogs_macos.mm`). `Platform::macLayout()` turns all of it on but the last.

**All but the AppKit part is shared code, on purpose**: every pull request compiles it, and it can be
looked at without a Mac by making `Platform_other.cpp` return true there and call
`app.setStyle(new AppStyle)` - a trial edit, not to be committed. Colours come from the palette when
painting, never stored, because the system can go from light to dark while the application runs.

`TabWidget` asks for scroll buttons and for names that are not shortened by itself. Those used to come
from forcing the Fusion style; the macOS one squeezes the tabs instead.

One name collision to keep straight: **two unrelated things are called "highlight"** — the
`Highlight` word list (`View → Highlight`) and the transient find-result row state
(`_findHighlightView`, `clearFindHighlight`).

## Driving the UI to verify a change

Menu bar items are scriptable, e.g.
`osascript -e 'tell application "System Events" to tell process "ECAppLog" to click menu item "Group categories" of menu 1 of menu bar item "View" of menu bar 1'`,
and reading a `screencapture -R x,y,w,h` PNG is the practical way to check what the window
actually shows.

**Qt popup and context menus are absent from the accessibility tree**, though: `AXShowMenu`
followed by keystrokes never activates an item. Anything reachable only from a context menu —
toggling a category onto a filter, clearing a category — cannot be automated and has to be
checked by hand.
