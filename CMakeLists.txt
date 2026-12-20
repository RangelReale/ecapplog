cmake_minimum_required(VERSION 3.20.0)

# The release check takes the first "project" followed by parentheses in this file for the version, so
# no comment above the real one may spell it that way.
#
# Must be set before the project command, otherwise the compiler probe bakes in the host SDK version
# and the binary ends up requiring the exact macOS release it was built on. 11.0 matches the
# LC_BUILD_VERSION minos of the bundled Qt 5.15 frameworks.
# Tests for empty rather than DEFINED so that a pre-existing cache holding an empty value is
# corrected too; an explicit -DCMAKE_OSX_DEPLOYMENT_TARGET=... is still respected.
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
endif()

project(ECAppLog LANGUAGES CXX VERSION 1.5.3)

#
# Basic cofiguration
#
SET (EXECUTABLE_OUTPUT_PATH ${PROJECT_BINARY_DIR}/bin)
SET (LIBRARY_OUTPUT_PATH ${PROJECT_BINARY_DIR}/bin)
LINK_DIRECTORIES(${LIBRARY_OUTPUT_PATH})
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules")

# What only one platform needs lives in that platform's folder, as files of the same names. Keep it
# there rather than in if() blocks here: CI decides which platforms a pull request has to build from
# the files it changes, and it cannot see inside a shared one.
if(WIN32)
    set(ECAPPLOG_PLATFORM windows)
elseif(APPLE)
    set(ECAPPLOG_PLATFORM macos)
else()
    set(ECAPPLOG_PLATFORM linux)
endif()
set(ECAPPLOG_PLATFORM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cmake/platform/${ECAPPLOG_PLATFORM}")

if(CMAKE_VERSION VERSION_LESS "3.7.0")
    set(CMAKE_INCLUDE_CURRENT_DIR ON)
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

#
# Options
#
option(ECAPPLOG_BUILD_INSTALLER "Build installer" OFF)
option(ECAPPLOG_BUILD_CONSOLE_EXE "Build console exe debug version" OFF)
option(ECAPPLOG_WITH_DEBUG_MENUS "Enable debug menus" OFF)

if(APPLE)
    include("${ECAPPLOG_PLATFORM_DIR}/Options.cmake")
endif()

#
# Project information
#
set(APP_NAME ${PROJECT_NAME})
set(APP_URL "https://github.com/RangelReale/ecapplog")
set(AUTHOR_NAME "Rangel Reale")
set(AUTHOR_EMAIL "rangelreale@gmail.com")
set(ORGANIZATION_NAME "rangelreale.com")
set(INVERSE_ORGANIZATION_NAME "com.rangelreale")
set(COMPANY "Rangel Reale")
set(COPYRIGHT "Copyright (c) 2018 Rangel Reale. All rights reserved.")
set(IDENTIFIER ${PROJECT_NAME})


#
# Find Packages
#
# The presets name Qt's folder below a root in aqtinstall's layout, for example 5.15.2/msvc2019_64.
# The root is the QT_ROOT environment variable, for a Qt folder that several projects share, or else
# .qt/ in the repository; scripts/setup.* download Qt into the same root. Configuring without a
# preset leaves this unset, and Qt is found through CMAKE_PREFIX_PATH as before.
if(ECAPPLOG_QT_SUBDIR)
    if(NOT "$ENV{QT_ROOT}" STREQUAL "")
        file(TO_CMAKE_PATH "$ENV{QT_ROOT}" _qt_root)
    else()
        set(_qt_root "${CMAKE_CURRENT_SOURCE_DIR}/.qt")
    endif()
    list(PREPEND CMAKE_PREFIX_PATH "${_qt_root}/${ECAPPLOG_QT_SUBDIR}")
endif()
set(QT5_COMPONENTS Widgets Network)
if (UNIX AND NOT APPLE)
    include_directories(${Qt5Gui_PRIVATE_INCLUDE_DIRS})
endif()
if (APPLE)
    # Hack for QtDebus dependency not being added in installer
    LIST(APPEND QT5_COMPONENTS DBus)
endif()
find_package(Qt5 COMPONENTS ${QT5_COMPONENTS} REQUIRED)

#
# External Dependencies
#
include(FetchContent)
FetchContent_Declare(
  ads
  GIT_REPOSITORY https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System
  GIT_TAG        3.8.2
)

set(ADS_VERSION 3.8.2)
set(BUILD_STATIC ON CACHE BOOL "Build static")
set(BUILD_EXAMPLES OFF CACHE BOOL "Don't build dock examples")
FetchContent_GetProperties(ads)
if(NOT ads_POPULATED)
  FetchContent_Populate(ads)
  add_subdirectory(${ads_SOURCE_DIR} ${ads_BINARY_DIR} EXCLUDE_FROM_ALL)
endif()

#
# Application
#
add_subdirectory(src)

#
# Installer
#
if (ECAPPLOG_BUILD_INSTALLER)

include(DeployQt)

set(CPACK_PACKAGE_NAME "ECAppLog")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "ECAppLog is a networked logging GUI")                    
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}") 
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGE_CONTACT "${AUTHOR_NAME} <${AUTHOR_EMAIL}>")
set(CPACK_PACKAGE_INSTALL_DIRECTORY ${PROJECT_NAME})
include("${ECAPPLOG_PLATFORM_DIR}/Package.cmake")

include(CPack)

#
# Release targets (make release / make release-check)
#
if (WIN32 OR APPLE)
    include("${ECAPPLOG_PLATFORM_DIR}/Release.cmake")
endif()

endif()
