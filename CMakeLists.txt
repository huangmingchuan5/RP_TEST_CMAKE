cmake_minimum_required(VERSION 3.22)

# ============================================================
# RP_TEST_CMAKE —— STM32L431VCTx 干净基础工程（CMake + GCC + Ninja）
#
#   MCU     : STM32L431VCTx (Cortex-M4F, 256KB Flash, 64KB RAM: 48K SRAM1 + 16K SRAM2)
#   HAL     : STM32L4xx HAL（Drivers/，取自 RP_BASE_CMAKE）
#   Toolchain: arm-none-eabi-gcc + Ninja
#
# 目录约定：
#   APP/      应用代码（main.c 等）             —— 自动收集 *.c
#   BSP/      板级驱动（BSP_KEY / BSP_LED ...）  —— 自动收集 *.c
#   platform/ 平台适配（初始化 / syscalls）      —— 自动收集 *.c
#   Drivers/  CMSIS + STM32L4xx HAL 驱动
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
# 用户代码：自动收集，新增 .c 后无需改本文件
# ------------------------------------------------------------
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/APP/*.c
)
file(GLOB_RECURSE BSP_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/BSP/*.c
)
file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/platform/*.c
)

# ------------------------------------------------------------
# L4 HAL 驱动源文件（与 RP_BASE_CMAKE 的 CubeMX 清单一致）
# ------------------------------------------------------------
set(HAL_DRIVER_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_cortex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_dma.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_dma_ex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_exti.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_flash.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_flash_ex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_flash_ramfunc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_gpio.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_pwr.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_pwr_ex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_rcc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_rcc_ex.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_uart.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Src/stm32l4xx_hal_uart_ex.c
)

set(PROJECT_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/startup_stm32l431xx.s
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/system_stm32l4xx.c
    ${PLATFORM_SOURCES}
    ${BSP_SOURCES}
    ${APP_SOURCES}
    ${HAL_DRIVER_SOURCES}
)

# ------------------------------------------------------------
# 头文件路径
# ------------------------------------------------------------
set(PROJECT_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/BSP
    ${CMAKE_CURRENT_SOURCE_DIR}/APP

    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32L4xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32L4xx_HAL_Driver/Inc/Legacy
)

# ------------------------------------------------------------
# 宏定义
# ------------------------------------------------------------
set(PROJECT_DEFINES
    USE_HAL_DRIVER
    STM32L431xx
    $<$<CONFIG:Debug>:DEBUG>
)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${PROJECT_SOURCES})
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${PROJECT_INCLUDE_DIRS})
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE ${PROJECT_DEFINES})

# Keil 关键字兼容（__packed 等）
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-include ${CMAKE_CURRENT_SOURCE_DIR}/platform/gcc_compat.h>
)

list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

target_link_libraries(${CMAKE_PROJECT_NAME}
    ${TOOLCHAIN_LINK_LIBRARIES}
)
