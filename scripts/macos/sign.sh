#!/bin/sh
# Signs an installed ECAppLog.app, from the inside out: libraries and plugins, frameworks, the app.
#
#   sh scripts/macos/sign.sh <app bundle> <identity>
#
# The release workflow runs it twice: ad hoc (identity "-") in the job that builds, because
# installing rewrites library paths and Apple Silicon refuses to start code whose signature no longer
# matches, and with the Developer ID in the job that holds the certificate.

set -eu

[ $# -eq 2 ] || { echo "usage: sh scripts/macos/sign.sh <app bundle> <identity>" >&2; exit 2; }
APP=$1
IDENTITY=$2

[ -d "$APP" ] || { echo "no such bundle: $APP" >&2; exit 1; }

# The hardened runtime is what notarization asks for, and it must stay off an ad hoc signature: it
# only loads libraries signed by the app's own team, an ad hoc signature has no team, and the app
# then dies at launch on its own Qt.
sign() {
    if [ "$IDENTITY" = "-" ]; then
        codesign --force --sign - "$1"
    else
        codesign --force --options runtime --timestamp --sign "$IDENTITY" "$1"
    fi
}

find "$APP/Contents" -type f -name '*.dylib' | while IFS= read -r library; do
    sign "$library"
done

for framework in "$APP"/Contents/Frameworks/*.framework; do
    [ -d "$framework" ] || continue
    sign "$framework"
done

sign "$APP"

codesign --verify --deep --strict --verbose=2 "$APP"
