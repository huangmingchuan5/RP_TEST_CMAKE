cmake_minimum_required(VERSION 3.22)

# ============================================================
# RP_TEST_CMAKE —— 干净的 STM32H743XIHx 基础工程（CMake + GCC + Ninja）
#
#   MCU     : STM32H743XIHx  (Cortex-M7, 2MB Flash, 1MB RAM)
#   RTOS    : ThreadX / NetXDUO / FileX / Lua / cJSON（已配置好，按需启用）
#   Toolchain: arm-none-eabi-gcc + Ninja
#
# 目录约定：
#   APP/      应用代码（main.c 等）           —— 自动收集 *.c
#   BSP/      板级驱动（BSP_KEY / BSP_LED ...）—— 自动收集 *.c
#   platform/ 平台适配（初始化 / syscalls）     —— 自动收集 *.c
#   cmake/sources.cmake  第三方库源文件清单（由 Keil 工程生成，勿手改）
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
# 源文件清单：第三方库（HAL / CMSIS / ThreadX / NetXDUO / FileX / Lua / cJSON）
# ------------------------------------------------------------
include(cmake/sources.cmake)

# 用户代码：自动收集，新增 .c 后无需改本文件
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/APP/*.c
)
file(GLOB_RECURSE BSP_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/BSP/*.c
)
file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/platform/*.c
)

set(PROJECT_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/startup_stm32h743xx.s

    ${PLATFORM_SOURCES}
    ${BSP_SOURCES}
    ${APP_SOURCES}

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
)

# ------------------------------------------------------------
# 头文件路径
# ------------------------------------------------------------
set(PROJECT_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP
    ${CMAKE_CURRENT_SOURCE_DIR}/APP

    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/CMSIS/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/CMSIS/Device/ST/STM32H7xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/STM32H7xx_HAL_Driver/Inc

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
)

# ------------------------------------------------------------
# 宏定义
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

# 第三方 RTOS 代码关闭一些会淹没输出的告警；platform/gcc_compat.h 提供 Keil 关键字兼容
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-Wno-unused-variable -Wno-unused-function -Wno-pointer-sign -Wno-address -Wno-attributes>
    $<$<COMPILE_LANGUAGE:C>:-include ${CMAKE_CURRENT_SOURCE_DIR}/platform/gcc_compat.h>
)

list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

target_link_libraries(${CMAKE_PROJECT_NAME}
    ${TOOLCHAIN_LINK_LIBRARIES}
)
