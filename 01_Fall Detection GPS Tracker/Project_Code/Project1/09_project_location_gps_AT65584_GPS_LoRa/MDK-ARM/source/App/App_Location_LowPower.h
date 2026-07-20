#ifndef __APP_LOCATION_LOWPOWER_H__
#define __APP_LOCATION_LOWPOWER_H__
#include "stm32f1xx_hal.h"
#include "Int_AT6558R.h"
#include "Int_QS100.h"
#include "rtc.h"

/**
 * @brief 定位器项目进入低功耗模式
 * 
 */
void App_Location_LowPower_Enter(void);

/**
 * @brief 定位器项目退出低功耗模式
 *
 */
void App_Location_LowPower_Exit(void);

#endif /* __APP_LOCATION_LOWPOWER_H__ */
