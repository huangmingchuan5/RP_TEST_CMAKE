cmake_minimum_required(VERSION 3.22)

# ============================================================
# RP_TEST_CMAKE —— DiagnosticBoard_V0.02 (STM32H743XIHx) 的 CMake 版
#
#   MCU     : STM32H743XIHx  (Cortex-M7, 2MB Flash, 1MB RAM)
#   RTOS    : ThreadX 6.4.0 + NetXDUO 6.4.0 + FileX 6.4.0
#   Toolchain: arm-none-eabi-gcc + Ninja
#
# 源文件清单见 cmake/sources.cmake（由 Keil project.uvprojx 自动生成）
# ============================================================

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# 工程名自动取「当前目录名」，复制模板到新目录后无需修改任何文件
get_filename_component(_AUTO_PROJECT_NAME "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
set(CMAKE_PROJECT_NAME "${_AUTO_PROJECT_NAME}")

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

enable_language(C ASM)

add_executable(${CMAKE_PROJECT_NAME})

# ------------------------------------------------------------
# 源文件清单（HAL / CMSIS / ThreadX / NetXDUO / FileX / Lua / APP / BSP ...）
# ------------------------------------------------------------
include(cmake/sources.cmake)

# 新增/修改的板级与平台代码：自动收集，无需改本文件
file(GLOB_RECURSE BSP_USER_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/BSP/*.c
)
file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/platform/*.c
)

set(PROJECT_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/startup_stm32h743xx.s
    ${PLATFORM_SOURCES}
    ${BSP_USER_SOURCES}

    ${HAL_DRIVER_SOURCES}
    ${CMSIS_SOURCES}

    ${THREADX_SOURCE_SOURCES}
    ${THREADX_PORTS_SOURCES}
    ${THREADX_PROFILE_SOURCES}
    ${NETXDUO_CORE_SOURCES}
    ${NETXDUO_PORTS_SOURCES}
    ${FILEX_SOURCE_SOURCES}
    ${FILEX_PORTS_SOURCES}

    ${LUA_SOURCES}
    ${CJSON_SOURCES}

    ${USER_SOURCES}
    ${APP_SOURCES}
    ${BSP_SOURCES}
    ${THIRDPARTCOMPONENT_SOURCES}
)

# ------------------------------------------------------------
# 头文件路径（与 Keil Cads/IncludePath 对齐，但 RTOS 端口换成 gnu）
# ------------------------------------------------------------
set(PROJECT_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/CMSIS/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/CMSIS/Device/ST/STM32H7xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/STM32H7xx_HAL_Driver/Inc

    ${CMAKE_CURRENT_SOURCE_DIR}/User
    ${CMAKE_CURRENT_SOURCE_DIR}/User/bsp
    ${CMAKE_CURRENT_SOURCE_DIR}/User/bsp/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/User/gd_app
    ${CMAKE_CURRENT_SOURCE_DIR}/User/gd_bsp
    ${CMAKE_CURRENT_SOURCE_DIR}/User/gd_netxduo
    ${CMAKE_CURRENT_SOURCE_DIR}/User/gd_ThirdPartComponent/cot_led

    ${CMAKE_CURRENT_SOURCE_DIR}/ThreadX/common/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/ThreadX/ports/cortex_m7/gnu/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/ThreadX/utility/execution_profile_kit

    ${CMAKE_CURRENT_SOURCE_DIR}/NetXDUO/common/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/NetXDUO/ports/cortex_m7
    ${CMAKE_CURRENT_SOURCE_DIR}/NetXDUO/ports/cortex_m7/gnu/inc

    ${CMAKE_CURRENT_SOURCE_DIR}/Filex/common/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Filex/ports/cortex_m7/gnu/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Filex/ports/cortex_m7

    ${CMAKE_CURRENT_SOURCE_DIR}/Lua/src
    ${CMAKE_CURRENT_SOURCE_DIR}/cJSON

    ${CMAKE_CURRENT_SOURCE_DIR}/BSP
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

# ------------------------------------------------------------
# 宏定义（与 Keil 工程 Cads/Define + Aads/Define 对齐）
# ------------------------------------------------------------
set(PROJECT_DEFINES
    USE_HAL_DRIVER
    STM32H743xx
    TX_ENABLE_FPU_SUPPORT
    TX_ENABLE_STACK_CHECKING
    TX_INCLUDE_USER_DEFINE_FILE
    TX_EXECUTION_PROFILE_ENABLE
    TX_CORTEX_M_EPK
    $<$<CONFIG:Debug>:DEBUG>
)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${PROJECT_SOURCES})
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${PROJECT_INCLUDE_DIRS})
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE ${PROJECT_DEFINES})

# Keil Aads 里单独给汇编定义的宏
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    $<$<COMPILE_LANGUAGE:ASM>:TX_ENABLE_EXECUTION_CHANGE_NOTIFY>
)

# 第三方 RTOS 代码关闭一些会淹没输出的告警
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-Wno-unused-variable -Wno-unused-function -Wno-pointer-sign -Wno-address -Wno-attributes>
    # Keil 关键字兼容（__packed 等），强制包含
    $<$<COMPILE_LANGUAGE:C>:-include ${CMAKE_CURRENT_SOURCE_DIR}/platform/gcc_compat.h>
)

list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

target_link_libraries(${CMAKE_PROJECT_NAME}
    ${TOOLCHAIN_LINK_LIBRARIES}
)
