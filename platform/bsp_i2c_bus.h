/**
  ******************************************************************************
  * @file    bsp_i2c_bus.h
  * @brief   I2C4 总线共享资源（PB8 = SCL / PB9 = SDA）。
  *
  *          一条总线上挂着三个器件：EEPROM(0x50)、AP3216C(0x1E)、MPU6050(0x68)。
  *          RTOS 多任务环境下必须串行化访问，本模块提供：
  *            - I2cBus_Init()：调度器启动前创建互斥量；
  *            - I2cBus_Take/Give：抢/放总线（带超时）；
  *            - I2cBus_Probe：探测某个 7 位地址是否有器件应答（扫描用）。
  ******************************************************************************
  */


#ifndef __IIC_BUS_H
#define __IIC_BUS_H
#include "main.h"

#define IIC_BUS_TIMEOUT_MS          100u
#define IIC_BUS_PROBE_TIMEOUT       3u
#define IIC_BUS_ERR_BUSY            0x21u



#endif    /* i2c_bus.h */