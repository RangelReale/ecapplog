# Finishes the bundle that macdeployqt made: removes plugins that this application never uses, adds
# the libraries macdeployqt could not find, and signs again what changed.
#
# Both exist because of libraries that name another one through @rpath, as Homebrew's webp and brotli
# do. macdeployqt cannot resolve such a name (its -libpath option does not feed into rpath
# resolution): it prints "Cannot resolve rpath", copies the first library and leaves the second out.
# The package then works on the Mac that built it, which has Homebrew, and on no other.
#
# The webp and TIFF image formats are dead weight: ECAppLog only ever renders its own PNG/ICNS
# resources, whose handlers are built into QtGui. libtiff goes with webp because it can link it.
#
# brotli is not: QtGui links freetype, which links libbrotlidec, which names @rpath/libbrotlicommon,
# and without that one the application does not start.
#
# Run via: cmake -DBUNDLE=<path.app> -DSIGN_IDENTITY=<ident> -P PruneMacBundle.cmake

if(NOT BUNDLE)
    message(FATAL_ERROR "BUNDLE must be set")
endif()
if(NOT SIGN_IDENTITY)
    message(FATAL_ERROR "SIGN_IDENTITY must be set")
endif()

set(_frameworks "${BUNDLE}/Contents/Frameworks")
set(_changed FALSE)

function(_run)
    execute_process(COMMAND ${ARGV} RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT _rc EQUAL 0)
        list(JOIN ARGV " " _command)
        message(FATAL_ERROR "${_command} failed: ${_err}")
    endif()
endfunction()

# An ad hoc signature takes no hardened runtime, see scripts/macos/sign.sh.
function(_sign path)
    if(SIGN_IDENTITY STREQUAL "-")
        _run(codesign --force --sign - "${path}")
    else()
        _run(codesign --force --options runtime --timestamp --sign "${SIGN_IDENTITY}" "${path}")
    endif()
endfunction()

# Globbed rather than named: the version suffixes (libwebp.7, libwebpmux.3, ...) change between
# upstream releases.
file(GLOB _prune
    "${BUNDLE}/Contents/PlugIns/imageformats/libqwebp.dylib"
    "${BUNDLE}/Contents/PlugIns/imageformats/libqtiff.dylib"
    "${_frameworks}/libtiff*.dylib"
    "${_frameworks}/libwebp*.dylib"
    "${_frameworks}/libsharpyuv*.dylib")
foreach(_p IN LISTS _prune)
    message(STATUS "Pruning unused ${_p}")
    file(REMOVE "${_p}")
    set(_changed TRUE)
endforeach()

# A library added here can name others, so it joins the queue.
file(GLOB _queue "${_frameworks}/*.dylib")
while(_queue)
    list(POP_FRONT _queue _library)
    get_filename_component(_own_name "${_library}" NAME)
    execute_process(COMMAND otool -L "${_library}" OUTPUT_VARIABLE _loads RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "otool failed for ${_library}")
    endif()
    string(REGEX MATCHALL "@rpath/[^ \n]+\\.dylib" _references "${_loads}")
    list(REMOVE_DUPLICATES _references)
    set(_rewritten FALSE)
    foreach(_reference IN LISTS _references)
        get_filename_component(_name "${_reference}" NAME)
        if(_name STREQUAL _own_name)
            continue()
        endif()
        if(NOT EXISTS "${_frameworks}/${_name}")
            set(_source "")
            foreach(_dir /opt/homebrew/lib /usr/local/lib)
                if(NOT _source AND EXISTS "${_dir}/${_name}")
                    set(_source "${_dir}/${_name}")
                endif()
            endforeach()
            if(NOT _source)
                message(FATAL_ERROR "${_own_name} needs ${_reference}, which is in no Homebrew folder")
            endif()
            message(STATUS "Adding ${_name}, which ${_own_name} needs")
            _run(cp -L "${_source}" "${_frameworks}/${_name}")
            _run(chmod u+w "${_frameworks}/${_name}")
            _run(install_name_tool -id "@executable_path/../Frameworks/${_name}" "${_frameworks}/${_name}")
            _sign("${_frameworks}/${_name}")
            list(APPEND _queue "${_frameworks}/${_name}")
        endif()
        _run(install_name_tool -change "${_reference}" "@executable_path/../Frameworks/${_name}" "${_library}")
        set(_rewritten TRUE)
    endforeach()
    if(_rewritten)
        _sign("${_library}")
        set(_changed TRUE)
    endif()
endwhile()

# Any change inside the bundle breaks the seal macdeployqt just applied. The other nested code is
# untouched and keeps its own valid signature.
if(_changed)
    _sign("${BUNDLE}")
endif()
