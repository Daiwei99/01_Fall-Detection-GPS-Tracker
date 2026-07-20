#ifndef __APP_MAIN_H__
#define __APP_MAIN_H__
#include "stdio.h"
#include "stm32f1xx_hal.h"
#include "Com_Delay.h"
#include "Int_DS3553.h"
#include "Com_Debug.h"
#include "Int_AT6558R.h"
#include <string.h>
#include <time.h>
#include "cJSON.h"
#include "Int_QS100.h"
#include "App_Location_LowPower.h"
#include "App_Location_Work.h"
#include "Int_LLCC68.h"

/**
 * @brief 项目的入口程序
 *
 */
void App_Main(void);

#endif /* __APP_MAIN_H__ */



