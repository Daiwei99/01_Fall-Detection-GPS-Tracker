#ifndef __COM_DELAY_H__
#define __COM_DELAY_H__

#include "stm32f1xx_hal.h"

/**
 * @brief 延时s秒
 * *
 * @param s
 */
void Com_Delay_s(uint16_t s);

/**
 * @brief 延时ms毫秒
 * *
 * @param ms
 */
void Com_Delay_ms(uint16_t ms);

/**
 * @brief 延时us微秒
 * *
 * @param us
 */
void Com_Delay_us(uint16_t us);

#endif /* __COM_DELAY_H__ */
