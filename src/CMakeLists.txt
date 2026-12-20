set(SRCS
	MainWindow.h
	MainWindow.cpp
	DetailWindow.h
	DetailWindow.cpp
	JsonFormat.h
	JsonFormat.cpp
	JsonScan.h
	JsonScan.cpp
	JsonHighlighter.h
	JsonHighlighter.cpp
	FindDialog.h
	FindDialog.cpp
	Highlight.h
	Highlight.cpp
	Config.h
	Config.cpp
	Server.h
	Server.cpp
	Data.h
	Data.cpp
	Widgets.h
	Widgets.cpp
	LogModel.h
	LogModel.cpp
	LogDelegate.h
	LogDelegate.cpp
	AppIcon.h
	AppStyle.h
	AppStyle.cpp
	LineIcon.h
	LineIcon.cpp
	ToolBar.h
	ToolBar.cpp
	UpdateNotifier.h
	UpdateNotifier.cpp
	Util.h
)

set(EXE_SRCS resources/ecapplog.qrc)
set(LIB_LINK ads::qtadvanceddocking)

# Here and not in cmake/platform/windows on purpose: this is the one generated header portable code reads,
# so it has to exist on every platform. resources/resources.h.in is not a substitute - it is only
# generated for Windows, and its macros are shaped for the .rc VERSIONINFO block.
configure_file(AppInfo.h.in ${CMAKE_CURRENT_BINARY_DIR}/AppInfo.h @ONLY)
list(APPEND SRCS ${CMAKE_CURRENT_BINARY_DIR}/AppInfo.h)

if (APPLE)
	list(APPEND SRCS platform/Platform.h platform/Platform_macos.cpp)
else()
	list(APPEND SRCS platform/Platform.h platform/Platform_other.cpp)
endif()

include("${ECAPPLOG_PLATFORM_DIR}/App.cmake")

add_library(ecapploglib STATIC ${SRCS})
target_link_libraries(ecapploglib Qt6::Widgets Qt6::Network ads::qtadvanceddocking shared::update_check)
target_compile_features(ecapploglib PRIVATE cxx_std_20)
# PUBLIC rather than PRIVATE so that AppInfo.h is reachable from main.cpp, which is compiled into
# the executable targets and not into this library. Both of them link ecapploglib, so the usage
# requirement carries the directory across.
target_include_directories(ecapploglib PUBLIC ${CMAKE_CURRENT_BINARY_DIR})

if (ECAPPLOG_WITH_DEBUG_MENUS)
	target_compile_definitions(ecapploglib PRIVATE ECAPPLOG_DEBUG_MENUS)
endif()

if (ECAPPLOG_BUILD_CONSOLE_EXE)
	# Executable: console
	qt_add_executable(ecapplog_console
		main.cpp
		${EXE_SRCS}
	)
	target_compile_features(ecapplog_console PRIVATE cxx_std_20)
	if (WIN32)
		target_include_directories(ecapplog_console PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/resources)
	endif()
	set_target_properties(ecapplog_console PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin_console
		LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin_console
	)
    if(ECAPPLOG_DISABLE_XCODE_CODESIGNING)
        set_target_properties(ecapplog_console PROPERTIES
            XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
        )
    endif()

	target_link_libraries(ecapplog_console PRIVATE ecapploglib Qt6::Widgets Qt6::Network Qt6::Svg ${LIB_LINK})
endif()

# Executable: main
qt_add_executable(ecapplog WIN32 MACOSX_BUNDLE
	main.cpp
	${EXE_SRCS}
)
target_compile_features(ecapplog PRIVATE cxx_std_20)
if (WIN32)
	target_include_directories(ecapplog PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/resources)
endif()
set_target_properties(ecapplog PROPERTIES
	MACOSX_BUNDLE ON
	MACOSX_RPATH ON
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER ${PROJECT_NAME}
    XCODE_ATTRIBUTE_PRODUCT_NAME ${PROJECT_NAME}
)
if(ECAPPLOG_DISABLE_XCODE_CODESIGNING)
    set_target_properties(ecapplog PROPERTIES
        XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
    )
endif()
# Svg for the docking system's buttons, whose icons are SVG files that Qt loads through a plugin. No
# code here calls it, so it is named for macdeployqt, which takes the plugin along only when the
# application links the module; DeployQt.cmake tells windeployqt the same.
target_link_libraries(ecapplog PRIVATE ecapploglib Qt6::Widgets Qt6::Network Qt6::Svg ${LIB_LINK})

# Install rules, and with ECAPPLOG_BUILD_INSTALLER the Qt runtime.
include("${ECAPPLOG_PLATFORM_DIR}/Install.cmake")
