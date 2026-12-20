# Included by src/CMakeLists.txt after its targets: paths are relative to src/.
install(TARGETS ecapplog RUNTIME DESTINATION bin CONFIGURATIONS Release COMPONENT Main)

# The Visual C++ runtime, into bin beside the exe: ecapplog.exe and the Qt DLLs both link it, and a
# PC that never had the redistributable installed has no copy. The component is what gets it
# packaged: without one the rule lands in "Unspecified", and CPACK_COMPONENTS_ALL names only Main,
# so the installer comes out without the DLLs and without a warning. The Universal CRT
# (api-ms-win-crt-*) stays out because it has been part of Windows since 10.
set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT Main)
include(InstallRequiredSystemLibraries)

if (ECAPPLOG_BUILD_INSTALLER)
    include(DeployQt)
    windeployqt(ecapplog)
endif()
