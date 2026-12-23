#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
从 Keil project.uvprojx 生成 cmake/sources.cmake。
用法: python tools/gen_sources.py <project.uvprojx 路径>
规则:
  - 只收 FileType 1(C)/2(ASM)/8(ASM) 的参与编译文件
  - 跳过 MDK-ARM 组（AC6 armasm 启动文件，GCC 用根目录 startup_stm32h743xx.s）
  - 跳过 SEGGER/HardFault 组（armasm 语法，GCC 不能用）
  - 跳过 User/ 目录（原厂业务代码已清除；BSP/ APP/ platform/ 由 CMakeLists 自动 glob）
  - ThreadX/ports/cortex_m7/ac6/* -> 替换为 gnu/* 端口（tx_initialize_low_level.S 取 gnu/example_build）
"""
import os, re, sys
import xml.etree.ElementTree as ET

if len(sys.argv) < 2:
    print(__doc__)
    sys.exit(1)

UVPROJX = sys.argv[1]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

GROUPS = [
    ('HAL_Driver', 'HAL_DRIVER_SOURCES'),
    ('CMSIS', 'CMSIS_SOURCES'),
    ('ThreadX/Source', 'THREADX_SOURCE_SOURCES'),
    ('ThreadX/Ports', 'THREADX_PORTS_SOURCES'),
    ('ThreadX/Profile', 'THREADX_PROFILE_SOURCES'),
    ('NetXDUO/Core', 'NETXDUO_CORE_SOURCES'),
    ('FileX/Source', 'FILEX_SOURCE_SOURCES'),
    ('Lua', 'LUA_SOURCES'),
    ('cJSON', 'CJSON_SOURCES'),
]

root = ET.parse(UVPROJX).getroot()
groups = {}
for g in root.find('.//Target').findall('.//Group'):
    gn = g.findtext('GroupName')
    files = []
    for f in g.findall('.//File'):
        if f.findtext('FileType') in ('1', '2', '8'):
            files.append(f.findtext('FilePath'))
    groups[gn] = files

def norm(p):
    parts = p.replace('\\', '/').split('/')
    assert parts[0] == '..' and parts[1] == '..', p
    return '/'.join(parts[2:])

lists = {}
for gn, fs in groups.items():
    out = []
    for p in fs:
        rel = norm(p)
        if gn == 'MDK-ARM' or gn == 'SEGGER/HardFault':
            continue
        # 原厂业务代码（User/ 下 gd_app、gd_bsp、bsp 等）已清除，不进入清单
        if rel.startswith('User/'):
            continue
        # NetXDUO/FileX 的 STM32 端口驱动依赖原厂 dm9162 / sdio / includes.h，暂不编译
        if gn in ('NetXDUO/Ports', 'FileX/Ports'):
            continue
        if rel.startswith('ThreadX/ports/cortex_m7/ac6/'):
            rel = rel.replace('ThreadX/ports/cortex_m7/ac6/', 'ThreadX/ports/cortex_m7/gnu/')
            if rel.endswith('tx_initialize_low_level.S'):
                rel = 'ThreadX/ports/cortex_m7/gnu/example_build/tx_initialize_low_level.S'
        out.append(rel)
    lists[gn] = out

dst = os.path.join(ROOT, 'cmake', 'sources.cmake')
with open(dst, 'w', encoding='utf-8', newline='\n') as fh:
    fh.write('# ============================================================\n')
    fh.write('# 源文件清单 —— 由 Keil project.uvprojx 自动生成，请勿手改\n')
    fh.write('# 重新生成: python tools/gen_sources.py <project.uvprojx>\n')
    fh.write('# ============================================================\n\n')
    for gn, var in GROUPS:
        fl = lists.get(gn, [])
        fh.write('set(%s\n' % var)
        for f in fl:
            fh.write('    ${CMAKE_CURRENT_LIST_DIR}/../%s\n' % f)
        fh.write(')\n\n')
        print('%-22s %4d' % (gn, len(fl)))
print('written:', dst)
