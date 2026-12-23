/*
*********************************************************************************************************
*
*   模块名称 : 通用功能函数库
*   文件名称 : gd_app_general_function.c
*   版    本 : V1.0
*   说    明 : 各种通用功能函数接口.
*
*   修改记录 :
*       版本号  日期         作者        说明
*       V1.0    2022-03-01 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2022-2033
*
*********************************************************************************************************
*/
#include "gd_app_general_function.h"

/* CRC低位字节值表 */
const unsigned char TabL[] =
{
	0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06,
	0x07, 0xC7, 0x05, 0xC5, 0xC4, 0x04, 0xCC, 0x0C, 0x0D, 0xCD,
	0x0F, 0xCF, 0xCE, 0x0E, 0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09,
	0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9, 0x1B, 0xDB, 0xDA, 0x1A,
	0x1E, 0xDE, 0xDF, 0x1F, 0xDD, 0x1D, 0x1C, 0xDC, 0x14, 0xD4,
	0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3,
	0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3,
	0xF2, 0x32, 0x36, 0xF6, 0xF7, 0x37, 0xF5, 0x35, 0x34, 0xF4,
	0x3C, 0xFC, 0xFD, 0x3D, 0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A,
	0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38, 0x28, 0xE8, 0xE9, 0x29,
	0xEB, 0x2B, 0x2A, 0xEA, 0xEE, 0x2E, 0x2F, 0xEF, 0x2D, 0xED,
	0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26,
	0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60,
	0x61, 0xA1, 0x63, 0xA3, 0xA2, 0x62, 0x66, 0xA6, 0xA7, 0x67,
	0xA5, 0x65, 0x64, 0xA4, 0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F,
	0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB, 0x69, 0xA9, 0xA8, 0x68,
	0x78, 0xB8, 0xB9, 0x79, 0xBB, 0x7B, 0x7A, 0xBA, 0xBE, 0x7E,
	0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
	0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71,
	0x70, 0xB0, 0x50, 0x90, 0x91, 0x51, 0x93, 0x53, 0x52, 0x92,
	0x96, 0x56, 0x57, 0x97, 0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C,
	0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E, 0x5A, 0x9A, 0x9B, 0x5B,
	0x99, 0x59, 0x58, 0x98, 0x88, 0x48, 0x49, 0x89, 0x4B, 0x8B,
	0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C,
	0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42,
	0x43, 0x83, 0x41, 0x81, 0x80, 0x40
} ;
/* CRC高位字节值表 */
const unsigned char TabH[] =
{
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
	0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
	0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
	0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
	0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
	0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
	0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
	0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
	0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40
} ;

#if 0 /* 2字节数据计算方式举例 */
uint8_t a[2] = {0x19, 0x94};
printf("a = %d\r\n", a[0] * 256 + a[1]);
printf("a = %d\r\n", (a[0] << 8) + a[1]);
#endif
#if 0 /* 3字节数据计算方式举例 */
uint8_t a[3] = {0x12, 0x34, 0x56};
printf("a = %d\r\n", (a[0] * 65536) + (a[1] * 256) + a[2]);
printf("a = %d\r\n", (a[0] << 16) + (a[1] << 8) + a[2]);
#endif
#if 0 /* 4字节数据计算方式举例 */
uint32_t b = 0;
uint8_t a[4] = {0x12, 0x34, 0x56, 0x78};
printf("a = %d\r\n", (a[0] * 16777216) + (a[1] * 65536) + (a[2] * 256) + a[3]);
for(uint8_t i = 0; i < 4; i++)
{
	b <<= 8;
	b |= a[i];
}
printf("b = %d\r\n", b);
#endif

/* 将整型数据转换成字符串，并通过以太网发送出去 */
//	iTemp = 1234556;
//	uint8_t string[16];
//	memset(string, 0, sizeof(string));
//	itoa(iTemp, (char *)string, 10);
//	gd_eth_robot_send(string, sizeof(string));

//	/* 将浮点数转换成字符串，并通过以太网发送出去 */
//	uint8_t strff[16];
//	memset(strff, 0, sizeof(strff));
//	sprintf((char *)strff, "%.3f", 3.335);
//	gd_eth_robot_send(strff, sizeof(strff));

///* 整合成字符串，并通过串口或以太网发送出去 */	
//	char caString[50] = {0};
//	sprintf(caString, "DI:Channel1-Channel6 is %d %d %d %d %d %d.\r\n", DI1_READ, DI2_READ, DI3_READ, DI4_READ, DI5_READ, DI6_READ);
//	gd_usartx_send(uart7handle, (uint8_t *)caString, strlen(caString));
//	gd_eth_robot_send(caString, strlen(caString));

///* 将字符串转换成整形 */
//	int str1=0;
//	char str2[10];
//	strcpy(str2,"123456789");
//	str1=atoi(str2);
//	printf("%d",str1);
//	运行结果为：123456789	
	

		
/*
*********************************************************************************************************
*   函 数 名: gd_float_to_hex
*   功能说明: 针对本项目，将float数据，转换成16进制数据,用于发送至遥控终端
*   形    参: _data  ：传感数据值
*             _r_data：处理后的16进制数据
*             _length：字节长度
*   返 回 值: -1：失败
*              0：成功
*              gd_float_to_hex(-2.55, angle_x, 3);
*********************************************************************************************************
*/
int8_t gd_float_to_hex(float _data, uint8_t *_r_data, uint8_t _length)
{
	uint32_t temp = 0;

	if(_length == 3)
	{
		if(_data < 0)
			temp = (uint32_t)(-_data * 100) | (1 << 23);
		else
			temp = _data * 100;

		_r_data[0] = (uint8_t)((temp & 0xff0000) >> 16);
		_r_data[1] = (uint8_t)((temp & 0xff00) >> 8);
		_r_data[2] = (uint8_t)(temp & 0xff) ;
	}
	else if(_length == 2)
	{
		if(_data < 0)
			temp = (uint32_t)(-_data * 100) | (1 << 15);
		else
			temp = _data * 100;

		_r_data[0] = (uint8_t)((temp & 0xff00) >> 8);
		_r_data[1] = (uint8_t)(temp & 0xff) ;
	}

	return 0;
}

/*
****************************************************************************
* 函 数 名： gd_generate_crc16
* 功能说明： 生成crc16校验数据
* 形    参： *_buf：待生成校验数据的数组
			 _len ：数组长度
* 返 回 值： 生成的2字节crc16校验数据
****************************************************************************
*/
uint16_t gd_generate_crc16(uint8_t *_buf, uint32_t _len)
{
	uint32_t index;
	uint8_t crcH = 0xFF;  /* 高CRC字节 */
	uint8_t crcL = 0xFF;  /* 低CRC字节 */


	while(_len--)
	{
		index = crcL ^ *_buf++;
		crcL = crcH	^ TabH[index];
		crcH = TabL[index];
	}
	return crcL << 8 | crcH;
}

/*
*********************************************************************************************************
*	函 数 名: gd_CRC16_Modbus
*	功能说明: 计算CRC。 用于Modbus协议。
*	形    参: _pBuf : 参与校验的数据
*			  _usLen : 数据长度
*	返 回 值: 16位整数值。 对于Modbus ，此结果高字节先传送，低字节后传送。
*
*   所有可能的CRC值都被预装在两个数组当中，当计算报文内容时可以简单的索引即可；
*   一个数组包含有16位CRC域的所有256个可能的高位字节，另一个数组含有低位字节的值；
*   这种索引访问CRC的方式提供了比对报文缓冲区的每一个新字符都计算新的CRC更快的方法；
*
*  注意：此程序内部执行高/低CRC字节的交换。此函数返回的是已经经过交换的CRC值；也就是说，该函数的返回值可以直接放置
*        于报文用于发送；
*********************************************************************************************************
*/
uint16_t gd_CRC16_Modbus(uint8_t *_pBuf, uint16_t _usLen)
{
	uint8_t ucCRCHi = 0xFF; /* 高CRC字节初始化 */
	uint8_t ucCRCLo = 0xFF; /* 低CRC 字节初始化 */
	uint16_t usIndex;  /* CRC循环中的索引 */

	while(_usLen--)
	{
		usIndex = ucCRCHi ^ *_pBuf++; /* 计算CRC */
		ucCRCHi = ucCRCLo ^ TabH[usIndex];
		ucCRCLo = TabL[usIndex];
	}
	return ((uint16_t) ucCRCHi << 8 | ucCRCLo);
}

/*
****************************************************************************
* 函 数 名： gd_generate_add8
* 功能说明： 生成ADD8校验数据
* 形    参： *_buf：将发送的数据数组指针
			 _len：数据数据组长度
* 返 回 值： checksum：返回生成的1字节校验数据
****************************************************************************
*/
uint8_t gd_generate_add8(uint8_t *_buf, uint8_t _len)
{
	uint8_t i;
	uint8_t checksum = 0;

	for(i = 0; i < _len; i++)
	{
		checksum += * (_buf++);
	}
	return checksum;
}

/*
****************************************************************************
* 函 数 名： gd_generate_add16_checkbytes
* 功能说明： 生成ADD16校验数据
* 形    参： *_buf：将发送的数据数组指针
			 _len：数据数据组长度
* 返 回 值： checksum：返回生成的2字节校验数据
****************************************************************************
*/
uint16_t gd_generate_add16(uint8_t *_buf, uint8_t _len)
{
	uint8_t i;
	uint16_t checksum = 0;

	for(i = 0; i < _len; i++)
	{
		checksum += * (_buf++);
	}
	return checksum;
}

/*
****************************************************************************
* 函 数 名： gd_verify_add16_checkbytes
* 功能说明： 验证ADD16校验数据
* 形    参： *_buf：接收到的数据数组指针
*			 _len ：接收到的数组长度
*			 _high：接收到的高位校验字节
*			 _low ：接收到的低位校验字节
* 返 回 值： -1：校验失败
*			  0：校验成功
****************************************************************************
*/
int8_t gd_verify_add16(uint8_t *_buf, uint8_t _len, uint8_t _high, uint8_t _low)
{
	uint8_t i;
	uint16_t checksum = 0;

	for(i = 0; i < _len; i++)
		checksum += * (_buf++);

//	printf("%.4x %.2x %.2x %.2x %.2x\r\n", checksum, (checksum >> 8), (checksum & 0x00FF), _high, _low);

	if(((checksum >> 8) == _high) && ((checksum & 0x00FF) == _low))
		return 0;
	else
		return -1;
}

/*
****************************************************************************
* 函 数 名： gd_find_character_numbers
* 功能说明： 查找指定的字符串中出现某个字符出现的个数
* 形    参： *_recv_buff：指定的字符串
*            _recv_c：待查找的字符
* 返 回 值： 返回字符出现的个数
****************************************************************************
*/
uint32_t gd_find_character_numbers(uint8_t *_recv_buff, uint8_t _recv_c)
{
	uint8_t len = 0;
	uint8_t cnt = 0;

	len = strlen((const char *) _recv_buff);

	while(len--)
	{
		if(_recv_c == _recv_buff[len])
			cnt++;
	}

	return cnt;
}

/*
****************************************************************************
* 函 数 名： gd_verify_ip_address_format
* 功能说明： 验证输入的字符串是否为正确的IP地址格式
* 形    参： *_recv_buff：输入的IP地址字符串
* 返 回 值： -1：验证失败
*			  0：验证成功
****************************************************************************
*/
int8_t gd_verify_ip_address_format(uint8_t *_recv_buff)
{
	uint8_t ip_temp[16];

	memset(ip_temp, 0, 16);
	memcpy(&ip_temp, _recv_buff, 16);

//	printf("ip_temp=%s\r\n", ip_temp);

	const char *del = ".";

	char *token = strtok((char *) ip_temp, del);
	int i = 0;
	int tem = 0;
	int8_t flag = 1;

	while(token != 0)
	{
		i++;
		tem = atoi(token);
		if(tem > 255 || tem < 0)
		{
//			printf("不是,ip地址的点分十进制大于等于0小于等于255\n");
			flag = -1;
			break;
		}

		token = strtok(0, del);

		if(i >= 5)
		{
//			printf("不是点分十进制的ip\n");
			flag = -2;
			break;
		}
	}
	if(i < 4 && flag)
	{
//		printf("不是点分十进制的ip\n");
		flag = -3;
	}
	if(flag)
	{
//		printf("是点分十进制的ip\n");
	}
	return flag;
}

/*
****************************************************************************
* 函 数 名： gd_verify_mac_address_format
* 功能说明： 验证输入的字符串是否为正确的MAC地址格式
* 形    参： *_recv_buff：输入的MAC地址字符串
* 返 回 值： -1：验证失败
*			  0：验证成功
****************************************************************************
*/
int8_t gd_verify_mac_address_format(uint8_t *_recv_buff)
{
	uint8_t mac_temp[20];

	memset(mac_temp, 0, 20);
	memcpy(&mac_temp, _recv_buff, 20);

//  printf("mac_temp=%s\r\n",mac_temp);

	if(strlen((const char *) mac_temp) != 17)
		return -1;

	char *strtmp = strtok((char *) mac_temp, "-");
	uint8_t hexnum = 0;

	while(strtmp != NULL)
	{
		if(strlen(strtmp) != 2)
			return -2;

		if((strtmp[0] >= '0' && strtmp[0] <= '9') || (strtmp[0] >= 'A' && strtmp[0] <= 'F') || (strtmp[0] >= 'a' && strtmp[0] <= 'f'))
		{
			if((strtmp[1] >= '0' && strtmp[1] <= '9') || (strtmp[1] >= 'A' && strtmp[1] <= 'F') || (strtmp[1] >= 'a' && strtmp[1] <= 'f'))
			{
				hexnum ++;
				strtmp = strtok(NULL, "-");
			}
			else
			{
				return -3;
			}
		}
		else
		{
			return -4;
		}
	}

	if(hexnum != 6)
		return -5;

	return 0;
}

/*
*********************************************************************************************************
*   函 数 名: gd_generate_bcc
*   功能说明: 生成BCC异或校验
*   形    参: _data：待校验数据
*             _data_length：待校验数据长度
*   返 回 值: bcc：校验结果
*********************************************************************************************************
*/
uint8_t gd_generate_bcc(uint8_t *_data, uint8_t _data_length)
{
	uint8_t bcc = 0x00;

	for(uint8_t i = 0; i < _data_length; i++)
	{
		bcc ^=  _data[i];
	}
	return bcc;
}

/*
*********************************************************************************************************
*   函 数 名: itoa
*   功能说明: 字符串
*   形    参: num: 要转换的整数，str: 转换后的字符串, radix: 转换进制数，如2,8,10,16 进制等。
*   返 回 值:
*********************************************************************************************************
*/
char* itoa(int num, char* str, int radix)
{
	char index[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"; //索引表
	unsigned unum;//存放要转换的整数的绝对值,转换的整数可能是负数
	int i = 0, j, k; //i用来指示设置字符串相应位，转换之后i其实就是字符串的长度；转换后顺序是逆序的，有正负的情况，k用来指示调整顺序的开始位置;j用来指示调整顺序时的交换。

	//获取要转换的整数的绝对值
	if(radix == 10 && num < 0)  //要转换成十进制数并且是负数
	{
		unum = (unsigned) - num; //将num的绝对值赋给unum
		str[i++] = '-'; //在字符串最前面设置为'-'号，并且索引加1
	}
	else unum = (unsigned) num; //若是num为正，直接赋值给unum

	//转换部分，注意转换后是逆序的
	do
	{
		str[i++] = index[unum % (unsigned) radix]; //取unum的最后一位，并设置为str对应位，指示索引加1
		unum /= radix; //unum去掉最后一位

	}
	while(unum); //直至unum为0退出循环

	str[i] = '\0'; //在字符串最后添加'\0'字符，c语言字符串以'\0'结束。

	//将顺序调整过来
	if(str[0] == '-') k = 1;  //如果是负数，符号不用调整，从符号后面开始调整
	else k = 0; //不是负数，全部都要调整

	char temp;//临时变量，交换两个值时用到
	for(j = k; j <= (i - 1) / 2; j++)  //头尾一一对称交换，i其实就是字符串的长度，索引最大值比长度少1
	{
		temp = str[j]; //头部赋值给临时变量
		str[j] = str[i - 1 + k - j]; //尾部赋值给头部
		str[i - 1 + k - j] = temp; //将临时变量的值(其实就是之前的头部值)赋给尾部
	}

	return str;//返回转换后的字符串

}

/*
*********************************************************************************************************
*   函 数 名: gd_CheckBitValue
*   功能说明: 判断某个字节（8位）中特定比特（bit）是1还是0
*   形    参: _ucValue：待校验的字节
*             _ucBit  ：第几位
*   返 回 值: 校验结果
*********************************************************************************************************
*/
uint8_t gd_CheckBitValue(uint8_t _ucValue, uint8_t _ucBit) 
{
    return (_ucBit < 8) ? ((_ucValue >> _ucBit) & 1) : 0;
}

char hex_chars[16] = "0123456789ABCDEF";
void hex_array_to_string(uint8_t *hex, char *output) {
    
    for (int i = 0; i < 6; i++) {
        // 处理每个字节的高4位
        output[i * 3] = hex_chars[(hex[i] >> 4) & 0x0F];
        // 处理每个字节的低4位
        output[i * 3 + 1] = hex_chars[hex[i] & 0x0F];
        // 在非最后一个字节后添加破折号
        if (i < 5) {
            output[i * 3 + 2] = '-';
        }
    }
    // 添加字符串结束符
    output[17] = '\0';
}

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/

