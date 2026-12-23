/*
*********************************************************************************************************
*
*   模块名称 : 移动端应用模块
*   文件名称 : gd_app_pad.c
*   版    本 : V1.0
*   说    明 : 用于实现与移动端的数据通信解析和后续控制.
*
*   修改记录 :
*       版本号  日期         作者        说明
*       V1.0    2025-09-17 gongdivip   正式发布
*       V1.1
*
*   Copyright (C), 2022-2033
*
*********************************************************************************************************
*/
#include "gd_app_pad.h"

/*
*********************************************************************************************************
*   函 数 名: gd_ParsePnsRecvData
*   功能说明: 解析移动端发送过来的数据
*   形    参: _ucpData: 接收到的数据
*             _ulBytes: 接收到的数据长度
*   返 回 值: -1：失败
*              0：成功
*********************************************************************************************************
*/
int8_t gd_ParsePadRecvData(uint8_t *_ucpData, uint32_t _ulBytes)
{
	uint32_t ulBytes = 0;
	
	ulBytes = _ulBytes;

#if 1
	log_trace("%s --> gd_ParsePadRecvData Receive Data Bytes = %d", __func__, ulBytes);
	for(uint8_t i = 0; i < ulBytes; i++)
		printf("%.2X ", _ucpData[i]);
#endif

#if 1 /* 字节5 */
	if(gd_CheckBitValue(_ucpData[5], 0))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 装备前进", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[5], 1))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 装备后退", __func__);
	}	
	else
	{

	}
	
	if(gd_CheckBitValue(_ucpData[5], 2))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 上输送轮正转", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[5], 3))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 下输送轮正转", __func__);
	}	
	else
	{

	}

	if(gd_CheckBitValue(_ucpData[5], 4))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 上输送轮反转", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[5], 5))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 下输送轮反转", __func__);
	}	
	else
	{

	}	

	if(gd_CheckBitValue(_ucpData[5], 6))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 上下输送轮正转", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[5], 7))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 上下输送轮反转", __func__);
	}	
	else
	{

	}	
#endif
#if 1 /* 字节6 */	
	if(gd_CheckBitValue(_ucpData[6], 0))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 断带下降", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[6], 1))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 断带上升", __func__);
	}	
	else
	{

	}	

	if(gd_CheckBitValue(_ucpData[6], 2))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 压实下降", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[6], 3))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 压实上升", __func__);
	}	
	else
	{

	}	

	if(gd_CheckBitValue(_ucpData[6], 4))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 卷带正转", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[6], 5))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 卷带反转", __func__);
	}	
	else
	{

	}	

	if(gd_CheckBitValue(_ucpData[6], 6))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 卷带架上升", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[6], 7))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 卷带架下降", __func__);
	}	
	else
	{

	}		
#endif
#if 1 /* 字节7 */	
	if(gd_CheckBitValue(_ucpData[7], 0))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 辅助机正转", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[7], 1))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 辅助机反转", __func__);
	}	
	else
	{

	}	

	if(gd_CheckBitValue(_ucpData[7], 2))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 机车灯1打开", __func__);
	}
	else
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 机车灯1关闭", __func__);		
	}
	
	if(gd_CheckBitValue(_ucpData[7], 3))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 机车灯2打开", __func__);
	}
	else
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 机车灯2关闭", __func__);		
	}

	if(gd_CheckBitValue(_ucpData[7], 4))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 机车灯3打开", __func__);
	}
	else
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 机车灯3关闭", __func__);		
	}

	if(gd_CheckBitValue(_ucpData[7], 5))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 机车灯4打开", __func__);
	}
	else
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 机车灯4关闭", __func__);		
	}

	if(gd_CheckBitValue(_ucpData[7], 6))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 报警灯状态1", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[7], 7))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 报警灯状态2", __func__);		
	}	
#endif	
#if 1 /* 字节8 */	
	if(gd_CheckBitValue(_ucpData[8], 0))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 报警灯状态3", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[8], 1))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 报警灯状态4", __func__);		
	}	
#endif	
#if 1 /* 字节9 */	
	if(gd_CheckBitValue(_ucpData[9], 0))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 一档", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[9], 1))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 二档", __func__);		
	}
	else if(gd_CheckBitValue(_ucpData[9], 2))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 三档", __func__);		
	}	
	else if(gd_CheckBitValue(_ucpData[9], 3))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 四档", __func__);		
	}	
	else if(gd_CheckBitValue(_ucpData[9], 4))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 五档", __func__);		
	}		
#endif	
#if 1 /* 字节10 */	
	if(gd_CheckBitValue(_ucpData[10], 0))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 软急停启动", __func__);
	}
	else
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 软急停关闭", __func__);		
	}

	if(gd_CheckBitValue(_ucpData[10], 1))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 本地控制模式", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[10], 2))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 移动端控制模式", __func__);
	}
	else if(gd_CheckBitValue(_ucpData[10], 3))
	{
		if(g_tPrintfFlg.bPad == _true_)
			log_trace("%s --> 辅助控制模式", __func__);
	}		
#endif		
	
	return 0;
}













/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
