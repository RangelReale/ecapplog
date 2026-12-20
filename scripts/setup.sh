#!/bin/sh
# Downloads the prebuilt Qt that the macos and linux presets build against. It goes into the folder
# named by the QT_ROOT environment variable, for a Qt folder that several projects share, or else
# into .qt/ at the repository root. Requires uv (https://docs.astral.sh/uv/).
#
# The macOS Qt is Intel-only: no Apple Silicon build of 5.15 was ever published. It serves to check
# a change; the released Apple Silicon package is built against Homebrew's qt@5 (preset macos-release).
#
# Keep the version the same here, in setup.ps1 and in CMakePresets.json.

set -eu

QT_VERSION=5.15.2

case "$(uname -s)" in
    Darwin) QT_HOST=mac;   QT_ARCH=clang_64; QT_ARCHIVES="qtbase qtsvg qttools" ;;
    Linux)  QT_HOST=linux; QT_ARCH=gcc_64;   QT_ARCHIVES="qtbase qtsvg icu" ;;
    *) echo "this script is for macOS and Linux; use scripts/setup.ps1 on Windows" >&2; exit 1 ;;
esac

ROOT=$(cd "$(dirname "$0")/.." && pwd)
QT_INSTALL_ROOT=${QT_ROOT:-$ROOT/.qt}
QT_DIR="$QT_INSTALL_ROOT/$QT_VERSION/$QT_ARCH"

if [ -d "$QT_DIR/lib/cmake/Qt5Widgets" ]; then
    echo "Qt $QT_VERSION already installed at $QT_DIR"
    exit 0
fi

if ! command -v uvx >/dev/null 2>&1; then
    echo "uv is required. Install it from https://docs.astral.sh/uv/ and run this script again." >&2
    exit 1
fi

# shellcheck disable=SC2086 # QT_ARCHIVES is a list
uvx --from aqtinstall aqt install-qt "$QT_HOST" desktop "$QT_VERSION" "$QT_ARCH" \
    -O "$QT_INSTALL_ROOT" --archives $QT_ARCHIVES

echo "Qt $QT_VERSION installed at $QT_DIR"
