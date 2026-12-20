#!/bin/sh
# Makes the disk image from an already signed ECAppLog.app: the app and a link to /Applications.
#
#   sh scripts/macos/package.sh <app bundle> <disk image>
#
# The release workflow uses this instead of cpack, because the job that holds the signing certificate
# runs nothing that the build produced, and cpack would need the build tree.

set -eu

[ $# -eq 2 ] || { echo "usage: sh scripts/macos/package.sh <app bundle> <disk image>" >&2; exit 2; }
APP=$1
DMG=$2

STAGE=$(mktemp -d)
MOUNT=$(mktemp -d)
trap 'rm -rf "$STAGE"; rmdir "$MOUNT" 2>/dev/null || true' EXIT
# ditto keeps the symbolic links inside the frameworks, which the signature covers.
ditto "$APP" "$STAGE/ECAppLog.app"
ln -s /Applications "$STAGE/Applications"

# hdiutil sometimes fails with "Resource busy" on a CI runner, and works when it runs again.
attempt=1
until hdiutil create -ov -srcfolder "$STAGE" -volname ECAppLog -fs HFS+ -format UDZO "$DMG"; do
    if [ "$attempt" -ge 5 ]; then
        echo "hdiutil failed $attempt times" >&2
        exit 1
    fi
    attempt=$((attempt + 1))
    echo "hdiutil failed; trying again in 15 seconds" >&2
    sleep 15
done

hdiutil attach -readonly -nobrowse -mountpoint "$MOUNT" "$DMG" > /dev/null
contents=$(cd "$MOUNT" && LC_ALL=C ls | tr '\n' '|')
signed=0
codesign --verify --deep --strict "$MOUNT/ECAppLog.app" || signed=$?
hdiutil detach "$MOUNT" > /dev/null
if [ "$contents" != "Applications|ECAppLog.app|" ]; then
    echo "the disk image holds: $contents" >&2
    exit 1
fi
[ "$signed" -eq 0 ] || { echo "the app's signature did not survive packaging" >&2; exit 1; }
echo "disk image: $DMG"
