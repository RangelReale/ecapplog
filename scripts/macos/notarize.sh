#!/bin/sh
# Signs a disk image, notarizes it with an App Store Connect API key and staples the ticket to it.
#
#   sh scripts/macos/notarize.sh <disk image> <identity>
#
# Needs NOTARY_KEY_FILE (the path of the .p8 file), NOTARY_KEY_ID and NOTARY_ISSUER. Building on a
# Mac uses cmake/modules/NotarizeMacPackage.cmake and a keychain profile instead.

set -eu

[ $# -eq 2 ] || { echo "usage: sh scripts/macos/notarize.sh <disk image> <identity>" >&2; exit 2; }
DMG=$1
IDENTITY=$2

: "${NOTARY_KEY_FILE:?set NOTARY_KEY_FILE to the path of the .p8 file}"
: "${NOTARY_KEY_ID:?set NOTARY_KEY_ID}"
: "${NOTARY_ISSUER:?set NOTARY_ISSUER}"

notary() {
    xcrun notarytool "$@" --key "$NOTARY_KEY_FILE" --key-id "$NOTARY_KEY_ID" --issuer "$NOTARY_ISSUER"
}

codesign --force --sign "$IDENTITY" --timestamp "$DMG"

# notarytool can exit 0 for a rejected submission, so the status it prints decides.
status=0
result=$(notary submit "$DMG" --wait) || status=$?
echo "$result"
if [ "$status" -ne 0 ] || ! echo "$result" | grep -q 'status: Accepted'; then
    id=$(echo "$result" | awk '/^ *id:/ { print $2; exit }')
    echo "Notarization failed. Apple's log:" >&2
    [ -z "$id" ] || notary log "$id" >&2 || true
    exit 1
fi

# Apple's ticket server sometimes drops the connection.
attempt=1
until xcrun stapler staple "$DMG"; do
    if [ "$attempt" -ge 5 ]; then
        echo "stapling failed $attempt times" >&2
        exit 1
    fi
    attempt=$((attempt + 1))
    echo "stapling failed; trying again in 30 seconds" >&2
    sleep 30
done
