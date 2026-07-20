#include "App_Location_Work.h"

App_Location_Data app_location_data;
uint8_t gps_data[1000] = {0};

//!========================================================================================================================================================================

/**
 * @brief 定位器项目初始化
 *
 */
void App_Location_Init(void)
{

    Int_AT6558R_Init();
    Int_DS3553_Init();
    // Int_QS100_Init();
    Int_LoRa_LLCC68_Init();
}

//!========================================================================================================================================================================

/**
 * @brief 获取STM32的设备ID（标识符）
 *
 */
void App_Location_GetUid()
{

    // 0XFF => 96 / 4 => 24
    // uint8_t uid[25] = {0};
    sprintf((char *)app_location_data.uid, "%08X%08X%08X", HAL_GetUIDw0(), HAL_GetUIDw1(), HAL_GetUIDw2());
}

//!========================================================================================================================================================================

/**
 * @brief
 *
 */
void App_Location_GetStepCount(void)
{

    // Int_DS3553_Init();
    // while (1)
    // {
    //     uint32_t step_count = Int_DS3553_GetStepCount();
    //     printf("step_count: %lu\n", step_count);
    //     Com_Delay_s(1);
    //     /* code */
    // }
    app_location_data.step = Int_DS3553_GetStepCount();
}

//!========================================================================================================================================================================


/**
 * @brief 测试AT6558R芯片
 *
 */
void App_Location_GetGPS1(void)
{

    Int_AT6558R_Init();

    while (1)
    {

        Int_AT6558R_GetGps(gps_data);
        Debug_Printfln("gps_data: %s", (char *)gps_data);
        Com_Delay_s(1);
        /* code */
    }
}

//!========================================================================================================================================================================

/**
 * @brief 解析GPS数据
 *
 */
void App_Location_GetGPS(void)
{

    char *gps_str = "$BDGSV,2,2,05,38,72,326,,0*48\r\n$GNRMC,070822.000,A,4006.81888,N,11621.89413,E,0.81,359.02,020624,,,A,V*02";

    char *rmc_str = strstr(gps_str, "$GNRMC") == NULL ? NULL : strstr(gps_str, "$GNRMC"); //! strstr => string + substring,在父字符串中查询子字符串，返回子字符串的位置，如果子字符串不存在，那么返回NULL
    Debug_Printf("rmc_str: %s\n", rmc_str);

    // !有效的RMC数据才会进行解析
    uint8_t state = 0;

    //!"%[^AV]",从字符串的第一个字符开始扫描，扫描到指定的字符时，就不再扫描,保留扫描结果
    //!"%*[^AV]",从字符串的第一个字符开始扫描，扫描到指定的字符时，就不再扫描,将扫描的结果丢弃
    sscanf(rmc_str, "%*[^AV]%c", &state);
    Debug_Printf("state: %c\n", state);
    if (state == 'A')
    {
        Debug_Printf("rmc data is ok\n");

        // !有效的RMC数据才会进行解析
        // 解析RMC数据中的经纬度
        uint8_t date[7] = {0};
        uint8_t time[7] = {0};
        double lat = 0;
        double lon = 0;
        sscanf(rmc_str, "%*6c,%6c%*4c,%*c,%lf,%*c,%lf,%*c,%*f,%*f,%6c", time, &lat, &lon, date);
 
        // Debug_Printfln("date: %s", date);
        // Debug_Printfln("time: %s", time);
        // 4006.81888 = 40 + 06.81888 /60
        app_location_data.lat = (uint8_t)(lat / 100) + (lat - (uint8_t)(lat / 100) * 100) / 60;
        app_location_data.lon = (uint8_t)(lon / 100) + (lon - (uint8_t)(lon / 100) * 100) / 60;
        // Debug_Printfln("lat: %lf", app_location_data.lat);
        // Debug_Printfln("lon: %lf", app_location_data.lon);

        // 解析RMC数据中的时间（GPS时间为UTC时间，此处保持UTC，不加8）
        uint16_t year = (date[4] - '0') * 10 + (date[5] - '0');  // 2024
        uint8_t month = (date[2] - '0') * 10 + (date[3] - '0');  // 06
        uint8_t day = (date[0] - '0') * 10 + (date[1] - '0');    // 02
        uint8_t hour = (time[0] - '0') * 10 + (time[1] - '0');   // UTC 07
        uint8_t minute = (time[2] - '0') * 10 + (time[3] - '0'); // 08
        uint8_t second = (time[4] - '0') * 10 + (time[5] - '0'); // 22

        // RTC
        struct tm tm1 = {0};
        tm1.tm_year = year + 100;
        tm1.tm_mon = month - 1;
        tm1.tm_mday = day;
        tm1.tm_hour = hour;
        tm1.tm_min = minute;
        tm1.tm_sec = second;
        // 将UTC时间转换为时间戳（以秒为单位）
        time_t utc_time = mktime(&tm1);
        // 将时间戳（以秒为单位）增加8小时，得到北京时间（UTC+8）
        time_t bj_timestamp = utc_time + 8 * 3600;
        // 将时间戳（以秒为单位）转换为北京时间
        struct tm *bj_time = localtime(&bj_timestamp);

        sprintf((char *)app_location_data.bj_date, "%4d-%02d-%02d %02d:%02d:%02d",
                bj_time->tm_year + 1900,
                bj_time->tm_mon + 1,
                bj_time->tm_mday,
                bj_time->tm_hour,
                bj_time->tm_min,
                bj_time->tm_sec);

        // Debug_Printf("%4d-%02d-%02d %02d:%02d:%02d\n",
        //              bj_time->tm_year + 1900,
        //              bj_time->tm_mon + 1, bj_time->tm_mday,
        //              bj_time->tm_hour, bj_time->tm_min,
        //              bj_time->tm_sec);

        /* code */
    }
}

//!========================================================================================================================================================================

void App_Location_SendData(void)
{
    // 1. 封装JSON
    //! JSON的操作特定步骤
    // 1. 创建JSON结构体
    cJSON *cjson_obj = cJSON_CreateObject();

    // 2. 向结构体中增加属性（变量）
    cJSON_AddNumberToObject(cjson_obj, "step_cnt", app_location_data.step);
    cJSON_AddStringToObject(cjson_obj, "bj_date", (char *)app_location_data.bj_date);
    cJSON_AddNumberToObject(cjson_obj, "lat", app_location_data.lat);
    cJSON_AddNumberToObject(cjson_obj, "lon", app_location_data.lon);
    cJSON_AddStringToObject(cjson_obj, "uid", (char *)app_location_data.uid);

    // 3. 将结构体转换为字符串（JSON字符串）
    char *json_str = cJSON_PrintUnformatted(cjson_obj);

    // 4. 发送JSON字符串
    // Int_QS100_SendDatas((uint8_t *)json_str, strlen((char *)json_str));
    Int_LoRa_LLCC68_SendData((uint8_t *)json_str, strlen((char *)json_str));

    // Debug_Printf("json_str: %s\n", json_str);

    // 5. 释放资源
    cJSON_free(json_str);
    cJSON_Delete(cjson_obj);
}

//!========================================================================================================================================================================

/**
 * @brief 定位器项目正常工作
 *
 */
void App_Location_Work(void)
{

    // 1. 获取UID
    App_Location_GetUid();

    // 2. 获取计步值
    App_Location_GetStepCount();

    // 3. 获取GPS数据
    App_Location_GetGPS();

    // 4. 发送数据
    App_Location_SendData();
}
