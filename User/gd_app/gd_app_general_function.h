#ifndef __GD_APP_GENERAL_FUNCTION_H
#define __GD_APP_GENERAL_FUNCTION_H

#include "includes.h"
#include "stm32h7xx_hal.h"

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/

/*****************************************************************************

                                  内部配置函数

******************************************************************************/

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
/* 生成crc16校验数据 */
uint16_t gd_generate_crc16(uint8_t *_buf, uint32_t _len);
/* 计算CRC。 用于Modbus协议 */
uint16_t gd_CRC16_Modbus(uint8_t *_pBuf, uint16_t _usLen);
/* 生成add8校验数据 */
uint8_t gd_generate_add8(uint8_t *_buf, uint8_t _len);
/* 生成add16校验数据 */
uint16_t gd_generate_add16(uint8_t *_buf, uint8_t _len);
/* 验证add16校验数据 */
int8_t gd_verify_add16(uint8_t *_buf, uint8_t _len, uint8_t _high, uint8_t _low);
/* 查找指定的字符串中出现某个字符出现的个数 */
uint32_t gd_find_character_numbers(uint8_t *_recv_buff, uint8_t _recv_c);
/* 验证输入的字符串是否为正确的IP地址格式 */
int8_t gd_verify_ip_address_format(uint8_t *_recv_buff);
/* 验证输入的字符串是否为正确的MAC地址格式 */
int8_t gd_verify_mac_address_format(uint8_t *_recv_buff);
/* 生成bcc校验数据 */
uint8_t gd_generate_bcc(uint8_t *_data, uint8_t _data_length);
/* itoa (表示 integer to alphanumeric)是把整型数转换成字符串的一个函数。 */
char* itoa(int num, char* str, int radix);
/* 判断某个字节（8位）中特定比特（bit）是1还是0 */
uint8_t gd_CheckBitValue(uint8_t _ucValue, uint8_t _ucBit) ;

void hex_array_to_string(uint8_t *hex, char *output);

#endif /* __GD_APP_GENERAL_FUNCTION_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
