# Sources and link libraries of the executable, included by src/CMakeLists.txt before its targets:
# paths are relative to src/.
set(ICON_FILE resources/ecapplog.icns)
set_source_files_properties(${ICON_FILE} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
list(APPEND EXE_SRCS ${ICON_FILE})

# The part that only AppKit can do, in Objective-C++.
list(APPEND SRCS platform/AttachedDialogs_macos.h platform/AttachedDialogs_macos.mm)
list(APPEND LIB_LINK "-framework AppKit")

# Identify MacOS bundle
set(MACOSX_BUNDLE_BUNDLE_NAME ${PROJECT_NAME})
set(MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION})
set(MACOSX_BUNDLE_LONG_VERSION_STRING ${PROJECT_VERSION})
# Full version, not major.minor: CFBundleShortVersionString is the version macOS shows the user
# (Finder's Get Info, the About box), and truncating it reported every 1.0.x build as "1.0".
set(MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})
set(MACOSX_BUNDLE_COPYRIGHT ${COPYRIGHT})
set(MACOSX_BUNDLE_GUI_IDENTIFIER ${IDENTIFIER})
set(MACOSX_BUNDLE_ICON_FILE ecapplog)
