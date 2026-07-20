#ifndef __INT_DS3553_H__
#define __INT_DS3553_H__
#include "stm32f1xx_hal.h"
#include "i2c.h"
#include "gpio.h"
#include "stdio.h"

#define DS3553_I2C_ADDR_W 0X4E
#define DS3553_I2C_ADDR_R 0X4F

#define REG_ADDR_ID 0X01
#define REG_ADDR_USER_SET 0XC3
#define REG_ADDR_CNT_L 0XC4
#define REG_ADDR_CNT_M 0XC5
#define REG_ADDR_CNT_H 0XC6

//!========================================================================================================================================================================

/**
 * @brief 初始化DS3553计步器芯片
 * 
 */
void Int_DS3553_Init(void);

/**
 * @brief 获取DS3553计步器芯片的计步次数
 * 
 * @return uint32_t 计步次数
 */
uint32_t Int_DS3553_GetStepCount(void);

#endif /* __INT_DS3553_H__ */
