# Sources and link libraries of the executable, included by src/CMakeLists.txt before its targets:
# paths are relative to src/.
set(ICON_FILE resources/ecapplog.ico)
# ecapplog.rc includes "resources.h" relative to its own directory first, so the header only
# exists as a template here - the generated copy is picked up via the include directory below.
configure_file(resources/resources.h.in ${CMAKE_CURRENT_BINARY_DIR}/resources/resources.h @ONLY)
SET( SRCS ${SRCS} ${CMAKE_CURRENT_BINARY_DIR}/resources/resources.h )
SET( EXE_SRCS ${EXE_SRCS} resources/ecapplog.rc )
