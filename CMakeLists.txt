cmake_minimum_required(VERSION 3.10)
if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "VITASDK environment variable is not set. Install VitaSDK first.")
endif()
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
project(MagicSurvivalVita C)
set(CMAKE_C_STANDARD 99)
add_executable(${PROJECT_NAME} main.c)
target_link_libraries(${PROJECT_NAME}
    vita2d
    SceCtrl_stub
    SceDisplay_stub
    SceGxm_stub
    SceSysmodule_stub
    ScePgf_stub
    ScePvf_stub
    SceCommonDialog_stub
    SceLibKernel_stub
    m
)
vita_create_self(eboot.bin ${PROJECT_NAME})
vita_create_vpk(${PROJECT_NAME}.vpk "MSV000001" eboot.bin
    VERSION "00.10"
    NAME "Magic Survival Vita"
)
