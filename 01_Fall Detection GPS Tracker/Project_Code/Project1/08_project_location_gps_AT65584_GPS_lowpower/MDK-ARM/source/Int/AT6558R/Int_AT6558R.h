#ifndef __INT_AT6558R_H__
#define __INT_AT6558R_H__
#include "stm32f1xx_hal.h"
#include "usart.h"
#include "string.h"
#include "Com_Debug.h"
#include "gpio.h"
/**
 * @brief 初始化AT6558R GPS模块
 * 
 */
void Int_AT6558R_Init(void);

/**
 * @brief 获取AT6558R GPS模块的GPS数据
 * 
 * 
 * @param gps GPS数据指针
 */
void Int_AT6558R_GetGps(uint8_t *gps);


void Int_AT6558R_LowPower_Enter(void);

void Int_AT6558R_LowPower_Exit(void);

#endif /* __INT_AT6558R_H__ */
