#ifndef __GD_BSP_WDT_H
#define __GD_BSP_WDT_H

/*****************************************************************************

                                 配置引脚宏定义

******************************************************************************/
#define WDT_LOW                     GPIO_PIN_RESET
#define WDT_HIG                     GPIO_PIN_SET

#define WDT_CONTROL_PIN             GPIO_PIN_0
#define WDT_CONTROL_PORT            GPIOA
#define WDT_CONTROL_CLK_ENABLE()    __HAL_RCC_GPIOA_CLK_ENABLE()

//#define WDT_CONTROL_TOGGLE()        HAL_GPIO_TogglePin(WDT_CONTROL_PORT, WDT_CONTROL_PIN)       /* 反转 WDT_CONTROL 控制引脚状态 */
//#define WDT_CONTROL_SET(senbit)     HAL_GPIO_WritePin(WDT_CONTROL_PORT, WDT_CONTROL_PIN, senbit) /* 设置 WDT_CONTROL 控制引脚为高或低 */
#define WDT_CONTROL_READ            HAL_GPIO_ReadPin(WDT_CONTROL_PORT, WDT_CONTROL_PIN)         /* 读取 WDT_CONTROL 控制引脚状态 */

#define WDT_SET_HIGH()    			WDT_CONTROL_PORT->BSRR = WDT_CONTROL_PIN
#define WDT_SET_LOW()    			WDT_CONTROL_PORT->BSRR = ((uint32_t)WDT_CONTROL_PIN << 16U)
#define WDT_TOGGLE()                if((WDT_CONTROL_PORT->ODR & WDT_CONTROL_PIN) == WDT_CONTROL_PIN){WDT_CONTROL_PORT->BSRR = (uint32_t)WDT_CONTROL_PIN << 16U;}else{WDT_CONTROL_PORT->BSRR = WDT_CONTROL_PIN;}

/*****************************************************************************

                                  内部配置函数

******************************************************************************/
static void gd_wdt_hard_config(void);

/*****************************************************************************

                                  外部调用函数

******************************************************************************/
void gd_wdt_config(void);
void gd_wdt_toggle(uint8_t _wdt_conrtol);
void gd_wdt_open(uint8_t _wdt_conrtol);
void gd_wdt_close(uint8_t _wdt_conrtol);

#endif /* __GD_BSP_WDT_H */

/*********************************************  ---- END_BY_GONGDIVIP ----  *********************************************/
