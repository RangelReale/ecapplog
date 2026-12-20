# CPack settings, included before include(CPack).
set(CPACK_COMPONENTS_ALL Main)
set(CPACK_COMPONENT_main_REQUIRED ON)

set(CPACK_GENERATOR "NSIS")

# The installer only adds files, so without this an update from a version built with another Qt leaves
# that Qt's libraries and plugins in the folder for good.
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)

set(CPACK_NSIS_PACKAGE_NAME ${APP_NAME})
set(CPACK_NSIS_DISPLAY_NAME ${APP_NAME})
set(CPACK_NSIS_URL_INFO_ABOUT ${APP_URL})
set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\ecapplog.exe")
set(CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/ecapplog.ico")
set(CPACK_NSIS_CREATE_ICONS_EXTRA
    "CreateShortCut '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\${APP_NAME}.lnk' '$INSTDIR\\\\bin\\\\${APP_NAME}.exe'")
set(CPACK_NSIS_DELETE_ICONS_EXTRA
    "Delete '$SMPROGRAMS\\\\$START_MENU\\\\${APP_NAME}.lnk'")
