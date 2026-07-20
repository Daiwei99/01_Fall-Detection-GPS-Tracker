#include "App_Location_LowPower.h"

/**
 * @brief 定位器项目---进入低功耗模式
 *
 */
void App_Location_LowPower_Enter(void)
{

    Int_AT6558R_LowPower_Enter();

    Int_QS100_LowPower_Enter();

    // 获取当前时间
    RTC_TimeTypeDef rtc_time;
    HAL_RTC_GetTime(&hrtc, &rtc_time, RTC_FORMAT_BIN);

    // 进入待机模式之前，配置RTC闹钟，用于唤醒STM32
    RTC_AlarmTypeDef rtc_alarm;

    rtc_alarm.AlarmTime.Hours = rtc_time.Hours;
    rtc_alarm.AlarmTime.Minutes = rtc_time.Minutes;
    rtc_alarm.AlarmTime.Seconds = rtc_time.Seconds + 5;

    HAL_RTC_SetAlarm(&hrtc, &rtc_alarm, RTC_FORMAT_BIN);

    // STM32进入低功耗模式(待机模式)

    // 清除待机模式标志位
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
    // 进入待机模式
    HAL_PWR_EnterSTANDBYMode();
}

//!========================================================================================================================================================================

/**
 * @brief 定位器项目---退出低功耗模式
 *
 */
void App_Location_LowPower_Exit(void)
{

    Int_AT6558R_LowPower_Exit();

    Int_QS100_LowPower_Exit();
}
