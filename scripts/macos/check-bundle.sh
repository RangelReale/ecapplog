#!/bin/sh
# Checks that ECAppLog.app carries every library it loads.
#
#   sh scripts/macos/check-bundle.sh <app bundle>
#
# The machine that builds the package has Qt, so a library that macdeployqt missed still loads there
# and is missing everywhere else. Starting the app proves nothing about that; reading the paths does.

set -eu

[ $# -eq 1 ] || { echo "usage: sh scripts/macos/check-bundle.sh <app bundle>" >&2; exit 2; }
APP=$1
MAIN="$APP/Contents/MacOS/ECAppLog"

[ -f "$MAIN" ] || { echo "$MAIN is missing" >&2; exit 1; }
[ -f "$APP/Contents/PlugIns/platforms/libqcocoa.dylib" ] \
    || { echo "the Qt platform plugin, libqcocoa.dylib, is missing" >&2; exit 1; }
# Without one there is no https, and the update check fails while everything else works.
ls "$APP"/Contents/PlugIns/tls/*.dylib > /dev/null 2>&1 \
    || { echo "the Qt TLS plugins are missing" >&2; exit 1; }

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

find "$APP/Contents" -type f | while IFS= read -r file; do
    case "$(file -b "$file")" in Mach-O*) printf '%s\n' "$file" ;; esac
done > "$WORK/files"

# Where a name after @rpath/ leads, from the folders that the file and the executable list. Absolute
# folders belong to the machine that built the package, so they do not count.
from_rpath() {
    for binary in "$1" "$MAIN"; do
        otool -l "$binary" | sed -n '/LC_RPATH/,/ path /s/^ *path \(.*\) (offset.*$/\1/p'
    done | while IFS= read -r folder; do
        case "$folder" in
            @executable_path*) folder="$APP/Contents/MacOS${folder#@executable_path}" ;;
            @loader_path*) folder="$(dirname "$1")${folder#@loader_path}" ;;
            *) continue ;;
        esac
        if [ -e "$folder/$2" ]; then printf '%s\n' "$folder/$2"; break; fi
    done
}

: > "$WORK/problems"
while IFS= read -r file; do
    # The first line names the file, and a library lists its own install name first.
    own=$(otool -D "$file" | sed -n 2p)
    otool -L "$file" | sed -n 's/^[[:space:]]*\(.*\) (compatibility.*$/\1/p' > "$WORK/libraries"
    while IFS= read -r library; do
        [ "$library" != "$own" ] || continue
        case "$library" in
            /usr/lib/*|/System/Library/*) continue ;;
            @executable_path/*) path="$APP/Contents/MacOS/${library#@executable_path/}" ;;
            @loader_path/*) path="$(dirname "$file")/${library#@loader_path/}" ;;
            @rpath/*) path=$(from_rpath "$file" "${library#@rpath/}") ;;
            *) path= ;;
        esac
        if [ -z "$path" ] || [ ! -e "$path" ]; then
            printf '%s needs %s\n' "${file#"$APP"/}" "$library" >> "$WORK/problems"
        fi
    done < "$WORK/libraries"
done < "$WORK/files"

if [ -s "$WORK/problems" ]; then
    echo "Not in the bundle, so missing on any other Mac:" >&2
    cat "$WORK/problems" >&2
    exit 1
fi
echo "$(wc -l < "$WORK/files" | tr -d ' ') binaries, every library they load is in the bundle or in macOS"

# The newest macOS that any piece was built for, which is the oldest one the README can promise.
newest=$(while IFS= read -r file; do
    otool -l "$file" | awk '/LC_BUILD_VERSION/ { on = 1 } on && $1 == "minos" { print $2; on = 0 }'
done < "$WORK/files" | sort -t. -k1,1n -k2,2n | tail -1)
echo "newest macOS a piece was built for: $newest"
