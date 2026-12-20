# CPack settings, included before include(CPack).
set(CPACK_GENERATOR "DragNDrop")

set(CPACK_DMG_VOLUME_NAME ${APP_NAME})

# Default would be "ECAppLog-1.0.6-Darwin.dmg", which tells a downloader nothing about which
# Mac it runs on. The release workflow gives its disk image the same name.
if("arm64" IN_LIST CMAKE_OSX_ARCHITECTURES AND "x86_64" IN_LIST CMAKE_OSX_ARCHITECTURES)
    set(_pkg_arch "universal")
elseif(CMAKE_OSX_ARCHITECTURES)
    set(_pkg_arch "${CMAKE_OSX_ARCHITECTURES}")
else()
    set(_pkg_arch "${CMAKE_SYSTEM_PROCESSOR}")
endif()
set(CPACK_PACKAGE_FILE_NAME
    "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-macOS-${_pkg_arch}")
set(CPACK_PRE_BUILD_SCRIPTS ${CMAKE_SOURCE_DIR}/cmake/modules/SignMacApplications.cmake)
set(CPACK_POST_BUILD_SCRIPTS ${CMAKE_SOURCE_DIR}/cmake/modules/NotarizeMacPackage.cmake)

# The pre/post build scripts run in a separate CMake process that only inherits CPACK_* vars.
set(CPACK_MAC_SIGN_IDENTITY "${ECAPPLOG_MAC_SIGN_IDENTITY}")
set(CPACK_MAC_NOTARIZE "${ECAPPLOG_NOTARIZE}")
set(CPACK_MAC_NOTARY_PROFILE "${ECAPPLOG_NOTARY_PROFILE}")
