# The MIT License (MIT)
#
# Copyright (c) 2018 Nathan Osman
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

find_package(Qt6 COMPONENTS Core REQUIRED)

# Retrieve the absolute path to qmake and then use that path to find
# the windeployqt and macdeployqt binaries
get_target_property(_qmake_executable Qt6::qmake IMPORTED_LOCATION)
get_filename_component(_qt_bin_dir "${_qmake_executable}" DIRECTORY)

# Only the Qt that the build uses: another version's tool on the PATH would stage another version's
# libraries.
find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}" NO_DEFAULT_PATH)
if(WIN32 AND NOT WINDEPLOYQT_EXECUTABLE)
    message(FATAL_ERROR "windeployqt not found")
endif()

find_program(MACDEPLOYQT_EXECUTABLE macdeployqt HINTS "${_qt_bin_dir}" NO_DEFAULT_PATH)
if(APPLE AND NOT MACDEPLOYQT_EXECUTABLE)
    message(FATAL_ERROR "macdeployqt not found")
endif()


# Add commands that copy the required Qt files to the same directory as the
# target after being built as well as including them in final installation
function(windeployqt target)

    # windeployqt adds files and never removes one, and the whole staging folder goes into the
    # installer, so a build tree that changes its Qt would package both of them. Dropped at configure
    # time, because that is when the Qt of a tree changes.
    set(_staged_qt "")
    if(EXISTS "${PROJECT_BINARY_DIR}/deployqt_version.txt")
        file(READ "${PROJECT_BINARY_DIR}/deployqt_version.txt" _staged_qt)
    endif()
    if(NOT _staged_qt STREQUAL Qt6_VERSION)
        file(GLOB _staged_dirs "${PROJECT_BINARY_DIR}/deployqt_*")
        if(_staged_dirs)
            file(REMOVE_RECURSE ${_staged_dirs})
        endif()
        file(WRITE "${PROJECT_BINARY_DIR}/deployqt_version.txt" "${Qt6_VERSION}")
    endif()

    # Run windeployqt immediately after build
    # Deploy all files in a deployqt sub directory so that we can copy it with
    # install() below
    # --no-compiler-runtime because windeployqt otherwise stages vc_redist.x64.exe whenever it runs
    # in a developer prompt, as it does in CI: 24 MB that nothing in the installer ever starts.
    # The Direct3D shader compilers and the software OpenGL serve Qt Quick, which is not used here,
    # and there are no translations to load. Svg is named because only the docking system's icons need
    # it, through a plugin, and windeployqt looks at what the executable links.
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E
            env PATH="${_qt_bin_dir}" "${WINDEPLOYQT_EXECUTABLE}"
                --svg
                --no-opengl-sw
                --no-system-d3d-compiler
                --no-system-dxc-compiler
                --no-translations
                --no-compiler-runtime
                \"$<TARGET_FILE:${target}>\"
                --dir ${PROJECT_BINARY_DIR}/deployqt_$<CONFIG>
        COMMENT "Deploying Qt..."
    )

    # Install the deployed files so CPack pick them up
    # Use "deployqt/" with a trailing slash so that CMake does not create a
    # "deployqt" directory in our destination directory
    install(
        DIRECTORY ${PROJECT_BINARY_DIR}/deployqt_Release/
        DESTINATION bin
        COMPONENT Main
        # Everything the Qt folder holds that fits the modules gets staged, so a Qt folder shared with
        # other projects would put their image formats, and Qt6Pdf with them, into this installer.
        # The only pictures here are PNG, which QtGui reads itself, and the docking system's SVG.
        # windeployqt copies these even when --exclude-plugins names them.
        REGEX "/imageformats/q(gif|icns|ico|jpeg|pdf|tga|tiff|wbmp|webp)\\.dll$" EXCLUDE
        PATTERN "Qt6Pdf.dll" EXCLUDE
        # Windows' own, copied from the machine that builds; every Windows that Qt 6 runs on has one.
        PATTERN "icuuc.dll" EXCLUDE
    )
endfunction()

# Add commands that copy the required Qt files to the application bundle
# represented by the target.
function(macdeployqt target)
    if(NOT ECAPPLOG_MAC_SIGN_IDENTITY)
        message(FATAL_ERROR
            "ECAPPLOG_MAC_SIGN_IDENTITY is required when ECAPPLOG_BUILD_INSTALLER is ON.\n"
            "List identities with: security find-identity -v -p codesigning")
    endif()
    # "-" signs ad hoc, as the release workflow's build job does: the job that holds the certificate
    # signs everything again. No hardened runtime there, see scripts/macos/sign.sh.
    if(ECAPPLOG_MAC_SIGN_IDENTITY STREQUAL "-")
        set(_sign_option "-codesign=-")
    else()
        set(_sign_option "-sign-for-notarization=${ECAPPLOG_MAC_SIGN_IDENTITY}")
    endif()
    # -sign-for-notarization implies -codesign, -hardened-runtime and -timestamp, and applies
    # them inside-out over every bundled framework and plugin. Hardened runtime is mandatory
    # for the notary service to accept the submission.
    # VERBATIM is required: a "Developer ID Application: Name (TEAMID)" identity contains spaces
    # and parentheses, and without it CMake escapes the spaces but leaves the parentheses bare,
    # which the shell then treats as a subshell. VERBATIM also means the bundle path must be
    # passed unquoted here (CMake quotes it), so use TARGET_BUNDLE_DIR rather than the
    # TARGET_FILE_DIR/../.. dance.
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${MACDEPLOYQT_EXECUTABLE}"
        "$<TARGET_BUNDLE_DIR:${target}>"
        -always-overwrite
        "${_sign_option}"
        VERBATIM
        COMMENT "Deploying Qt and signing..."
    )
endfunction()

mark_as_advanced(WINDEPLOYQT_EXECUTABLE MACDEPLOYQT_EXECUTABLE)
