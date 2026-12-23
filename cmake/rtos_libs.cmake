# ============================================================
# rtos_libs.cmake —— ThreadX 6.4.0 / NetXDUO 6.4.0 / FileX 6.4.0
#                    针对 STM32L431 (Cortex-M4F, GNU 端口) 的静态库构建
# ============================================================

set(TX_DIR    ${CMAKE_CURRENT_SOURCE_DIR}/ThreadX)
set(NX_DIR    ${CMAKE_CURRENT_SOURCE_DIR}/NetXDUO)
set(FX_DIR    ${CMAKE_CURRENT_SOURCE_DIR}/Filex)
set(CFG_DIR   ${CMAKE_CURRENT_SOURCE_DIR}/rtos_config)

# ------------------------------------------------------------
# 1. ThreadX (内核 + Cortex-M4/GNU 端口汇编)
# ------------------------------------------------------------
file(GLOB TX_COMMON_SOURCES CONFIGURE_DEPENDS ${TX_DIR}/common/src/*.c)

set(TX_PORT_SOURCES
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_thread_context_restore.S
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_thread_context_save.S
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_thread_interrupt_control.S
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_thread_interrupt_disable.S
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_thread_interrupt_restore.S
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_thread_schedule.S
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_thread_stack_build.S
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_thread_system_return.S
    ${TX_DIR}/ports/cortex_m4/gnu/src/tx_timer_interrupt.S
    ${TX_DIR}/ports/cortex_m4/gnu/example_build/tx_initialize_low_level.S
)

add_library(threadx STATIC ${TX_COMMON_SOURCES} ${TX_PORT_SOURCES})
target_include_directories(threadx PUBLIC
    ${TX_DIR}/common/inc
    ${TX_DIR}/ports/cortex_m4/gnu/inc
    ${CFG_DIR}
)
# PUBLIC 让应用层 .c 也拿到相同宏，保证结构体/端口定义一致
target_compile_definitions(threadx PUBLIC TX_INCLUDE_USER_DEFINE_FILE)
target_compile_options(threadx PRIVATE $<$<COMPILE_LANGUAGE:C>:-w>)

# ------------------------------------------------------------
# 2. NetXDUO (协议栈核心；无网络驱动默认，仅用于协议栈与回环)
# ------------------------------------------------------------
file(GLOB NX_SOURCES CONFIGURE_DEPENDS ${NX_DIR}/common/src/*.c)
add_library(netxduo STATIC ${NX_SOURCES})
target_include_directories(netxduo PUBLIC
    ${NX_DIR}/common/inc
    ${NX_DIR}/ports/cortex_m4/gnu/inc
    ${CFG_DIR}
)
target_compile_definitions(netxduo PUBLIC NX_INCLUDE_USER_DEFINE_FILE)
target_link_libraries(netxduo PUBLIC threadx)
target_compile_options(netxduo PRIVATE $<$<COMPILE_LANGUAGE:C>:-w>)

# ------------------------------------------------------------
# 3. FileX (FAT 文件系统核心；端口使用 generic fx_port.h)
# ------------------------------------------------------------
file(GLOB FX_SOURCES CONFIGURE_DEPENDS ${FX_DIR}/common/src/*.c)
add_library(filex STATIC ${FX_SOURCES})
target_include_directories(filex PUBLIC
    ${FX_DIR}/common/inc
    ${FX_DIR}/ports/cortex_m4/gnu/inc
    ${CFG_DIR}
)
target_compile_definitions(filex PUBLIC FX_INCLUDE_USER_DEFINE_FILE)
target_link_libraries(filex PUBLIC threadx)
target_compile_options(filex PRIVATE $<$<COMPILE_LANGUAGE:C>:-w>)
