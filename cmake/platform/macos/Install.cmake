# Included by src/CMakeLists.txt after its targets: paths are relative to src/.
# Hack for QtDebus dependency not being added in installer
target_link_libraries(ecapplog ecapploglib Qt5::DBus)

install(TARGETS ecapplog BUNDLE DESTINATION . RUNTIME DESTINATION bin CONFIGURATIONS Release COMPONENT Main)
set_source_files_properties(resources/ecapplog.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
# The Finder, the Dock and the disk image show the bundle's file name, not CFBundleName, so the bundle
# carries the application's name. A build tree made before the rename keeps showing the old one on a
# case-insensitive disk: delete bin/ecapplog.app there once.
set_target_properties(ecapplog
    PROPERTIES
    OUTPUT_NAME "${PROJECT_NAME}"
    MACOSX_BUNDLE_BUNDLE_NAME "${PROJECT_NAME}"
    MACOSX_BUNDLE_INFO_STRING "${PROJECT_NAME} Copyright (c) 2022 Rangel Reale"
    MACOSX_BUNDLE_ICON_FILE ecapplog.icns
    MACOSX_BUNDLE_GUI_IDENTIFIER "${PROJECT_NAME}"
    MACOSX_BUNDLE_LONG_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_COPYRIGHT "Copyright (c) 2022 Rangel Reale"
)

if (ECAPPLOG_BUILD_INSTALLER)
    include(DeployQt)
    macdeployqt(ecapplog)
endif()
