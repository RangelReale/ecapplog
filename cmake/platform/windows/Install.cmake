# Included by src/CMakeLists.txt after its targets: paths are relative to src/.
install(TARGETS ecapplog RUNTIME DESTINATION bin CONFIGURATIONS Release COMPONENT Main)

if (ECAPPLOG_BUILD_INSTALLER)
    include(DeployQt)
    windeployqt(ecapplog)
endif()
