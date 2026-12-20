# Objective-C++, for the AppKit code in src/platform. Enabled here because a language has to be enabled
# in the top folder, after the project command, and this file is included there.
set(CMAKE_OBJCXX_STANDARD 17)
set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
enable_language(OBJCXX)

# Signing and notarization options, included before anything reads them.
option(ECAPPLOG_DISABLE_XCODE_CODESIGNING "Disable codesigning in XCode" OFF)
option(ECAPPLOG_NOTARIZE "Notarize and staple the package (needs network + credentials)" OFF)

# A "Developer ID Application" identity is required to distribute outside the App Store.
# List available ones with: security find-identity -v -p codesigning
# Accepts either the full name or the SHA-1 hash.
SET(ECAPPLOG_XCODE_CODE_SIGN_IDENTITY CACHE STRING "Deprecated alias for ECAPPLOG_MAC_SIGN_IDENTITY")
set(ECAPPLOG_MAC_SIGN_IDENTITY "${ECAPPLOG_XCODE_CODE_SIGN_IDENTITY}" CACHE STRING
    "Developer ID Application identity (name or SHA-1 hash)")

# Created once with:
#   xcrun notarytool store-credentials "ecapplog-notary" \
#       --apple-id <email> --team-id <TEAMID> --password <app-specific-password>
set(ECAPPLOG_NOTARY_PROFILE "ecapplog-notary" CACHE STRING
    "notarytool keychain profile name")
