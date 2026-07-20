#include "App_Main.h"

/**
 * @brief 测试延时函数
 *
 */
// void test_delay(void){

//     HAL_Delay(1000);
//     printf("test_delay....\n");
//     for (uint16_t i = 0; i < 1000; i++)
//     {

//         Com_Delay_us(1000);
//         /* code */
//     }
//     printf("test_delay end....\n");

// }

//!========================================================================================================================================================================

uint8_t gps_data1[1000] = {0};
/**
 * @brief 测试AT6558R芯片
 *
 */
void Test_AT6558R(void)
{

    Int_AT6558R_Init();

    while (1)
    {

        Int_AT6558R_GetGps(gps_data1);
        Debug_Printfln("gps_data: %s", (char *)gps_data1);
        Com_Delay_s(1);
        /* code */
    }
}

//!========================================================================================================================================================================

/**
 * @brief 测试DS3553芯片
 *
 */
void Test_DS3553(void)
{

    Int_DS3553_Init();
    while (1)
    {
        uint32_t step_count = Int_DS3553_GetStepCount();
        printf("step_count: %lu\n", step_count);
        Com_Delay_s(1);
        /* code */
    }
}

//!========================================================================================================================================================================

/**
 * @brief 解析GPS数据
 *
 */
void Test_GPS_Parse(void)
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

        Debug_Printfln("date: %s", date);
        Debug_Printfln("time: %s", time);
        // 4006.81888 = 40 + 06.81888 /60
        lat = (uint8_t)(lat / 100) + (lat - (uint8_t)(lat / 100) * 100) / 60;
        lon = (uint8_t)(lon / 100) + (lon - (uint8_t)(lon / 100) * 100) / 60;
        Debug_Printfln("lat: %lf", lat);
        Debug_Printfln("lon: %lf", lon);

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

        Debug_Printf("%4d-%02d-%02d %02d:%02d:%02d\n",
                     bj_time->tm_year + 1900,
                     bj_time->tm_mon + 1, bj_time->tm_mday,
                     bj_time->tm_hour, bj_time->tm_min,
                     bj_time->tm_sec);

        /* code */
    }
}
//!========================================================================================================================================================================

/**
 * @brief 获取STM32的设备ID（标识符）
 *
 */
void Test_GPS_ID()
{

    // 0XFF => 96 / 4 => 24
    uint8_t uid[25] = {0};
    sprintf((char *)uid, "%08X%08X%08X", HAL_GetUIDw0(), HAL_GetUIDw1(), HAL_GetUIDw2());
    Debug_Printf("uid: %s\n", uid);
}

//!========================================================================================================================================================================

/**
 * @brief 测试GPS JSON解析
 *
 */
void Test_GPS_JSON()
{

    //! JSON的操作特定步骤
    // 1. 创建JSON结构体
    cJSON *cjson_obj = cJSON_CreateObject();

    // 2. 向结构体中增加属性（变量）
    cJSON_AddNumberToObject(cjson_obj, "step_cnt", 1000);
    cJSON_AddStringToObject(cjson_obj, "bj_date", "2024-06-02 15:08:22");

    // 3. 将结构体转换为字符串（JSON字符串）
    char *json_str = cJSON_PrintUnformatted(cjson_obj);
    Debug_Printf("json_str: %s\n", json_str);

    // 4. 释放资源
    cJSON_free(json_str);
    cJSON_Delete(cjson_obj);
}

//!========================================================================================================================================================================

/**
 * @brief 测试GPS JSON解析
 *
 */
void Test_GPS_QS100(void)
{
    Int_QS100_Init();
    Int_QS100_SendDatas("abc",3);
}

//!========================================================================================================================================================================

/**
 * @brief 项目的入口程序
 *
 */
void App_Main(void)
{

    Debug_Printf("App Main Start...\n");

    // test_delay();
    // Test_DS3553();
    // Test_AT6558R();
    // Test_GPS_Parse();
    // Test_GPS_ID();
    // Test_GPS_JSON();
    // Test_GPS_QS100();

    // 1. 退出低功耗
    App_Location_LowPower_Exit();
    Debug_Printf("App_Location_LowPower_Exit...\n");
    HAL_Delay(1000);

    // 2. 初始化
    App_Location_Init();
    Debug_Printf("App_Location_Work_Init...\n");
    HAL_Delay(1000);

    // 3. 正常工作
    App_Location_Work();
    Debug_Printf("App_Location_Work...\n");
    HAL_Delay(1000);

    // 4. 进入低功耗
    Debug_Printf("App_Location_LowPower_Enter...\n");
    App_Location_LowPower_Enter();

    // Int_LoRa_LLCC68_Init();
    // while (1)
    // {
    //     Int_LoRa_LLCC68_SendData("hello world",11);
    //     HAL_Delay(3000);
    //     /* code */
    // }
    
}

//!========================================================================================================================================================================
