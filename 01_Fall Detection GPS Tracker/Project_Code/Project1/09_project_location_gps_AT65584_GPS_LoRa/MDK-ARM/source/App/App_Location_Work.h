#ifndef __APP_LOCATION_WORK_H__
#define __APP_LOCATION_WORK_H__

#include "stm32f1xx_hal.h"
#include "Int_AT6558R.h"
#include "Int_DS3553.h"
#include "Int_QS100.h"
#include "time.h"
#include "stdio.h"
#include "cJSON.h"
#include <string.h>
#include "Int_LLCC68.h"



typedef struct 
{
    uint8_t uid[25];
    uint8_t bj_date[20];
    double lat;
    double lon;
    uint32_t step;
    /* data */
} App_Location_Data;

/**
 * @brief 定位器项目正常工作初始化
 * 
 */
void App_Location_Init(void);

/**
 * @brief 定位器项目正常工作
 * 
 */
void App_Location_Work(void);

#endif /* __APP_LOCATION_WORK_H__ */
