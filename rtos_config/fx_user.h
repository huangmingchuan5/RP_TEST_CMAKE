/*
 * fx_user.h —— FileX 配置
 */
#ifndef __FX_USER_H__
#define __FX_USER_H__

/* 默认配置：支持标准 FAT12/FAT16/FAT32（含 exFAT 看 fx_api.h 默认开关） */
/* 如后续 Flash 紧张，可在此加：
#define FX_DISABLE_EXFAT
#define FX_DISABLE_LONG_NAMES
*/

/* FX_MEDIA 内嵌 256 个扇区缓存控制块（约 9.4KB）；实际 media_memory 仅 1KB（2 个槽），
   收紧到 4 可省约 8KB RAM */
#define FX_MAX_SECTOR_CACHE 4

#endif /* __FX_USER_H__ */
