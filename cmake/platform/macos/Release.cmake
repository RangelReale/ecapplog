# The release and release-check targets, included after include(CPack).
# "make release-check" verifies an already-packaged DMG without publishing anything.
add_custom_target(release-check
    COMMAND "${CMAKE_SOURCE_DIR}/scripts/release-mac.sh"
            --build-dir "${CMAKE_BINARY_DIR}"
            --version "${PROJECT_VERSION}"
            --verify-only
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    USES_TERMINAL
    COMMENT "Verifying the macOS package is signed, notarized and stapled"
    VERBATIM)

# "make release" builds, packages, verifies, tags and uploads to GitHub Releases.
# USES_TERMINAL so the script's confirmation prompt is actually visible and answerable.
add_custom_target(release
    COMMAND "${CMAKE_CPACK_COMMAND}"
            -C $<CONFIG>
            --config "${CMAKE_BINARY_DIR}/CPackConfig.cmake"
            -B "${CMAKE_BINARY_DIR}"
    COMMAND "${CMAKE_SOURCE_DIR}/scripts/release-mac.sh"
            --build-dir "${CMAKE_BINARY_DIR}"
            --version "${PROJECT_VERSION}"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    USES_TERMINAL
    COMMENT "Packaging and publishing the macOS release"
    VERBATIM)
# Depend on the app rather than shelling out to a nested build of this same tree.
add_dependencies(release ecapplog)
