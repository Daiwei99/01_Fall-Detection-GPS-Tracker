#include "App_Main.h"

/**
 * @brief 测试延迟函数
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

uint8_t gps_data[1000] = {0};
/**
 * @brief 测试AT6558R GPS模块
 *
 */
void Test_AT6558R(void)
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
 * @brief 测试DS3553模块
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
 * @brief 测试GPS数据解析
 *
 */
void Test_GPS_Parse(void){

    char *gps_str = "$BDGSV,2,2,05,38,72,326,,0*48\r\n$GNRMC,070822.000,A,4006.81888,N,11621.89413,E,0.81,359.02,020624,,,A,V*02";

    char *rmc_str = strstr(gps_str, "$GNRMC") == NULL ? NULL : strstr(gps_str, "$GNRMC"); //! strstr => string + substring,在父字符串中查询子字符串，返回子字符串的位置，如果子字符串不存在，那么返回NULL

    Debug_Printf("rmc_str: %s\n", rmc_str);

    //解析RMC状态
    uint8_t state = 0;

    //!"%[^AV]",从字符串的第一个字符开始扫描，扫描到指定的字符时，就不再扫描,保留扫描结果
    //!"%*[^AV]",从字符串的第一个字符开始扫描，扫描到指定的字符时，就不再扫描,将扫描的结果丢弃
    sscanf(rmc_str, "%*[^AV]%c", &state);
    Debug_Printf("state: %c\n", state);
    if (state == 'A')
    {
        Debug_Printf("rmc data is ok\n");

        //解析RMC数据中的日期、时间、纬度、经度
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
        /* code */
    }
    
    
}
//!========================================================================================================================================================================

/**
 * @brief 项目的入口程序
 * 
 */
void App_Main(void)
{

    Debug_Printf("App Main Start....\n");

    // test_delay();
    // Test_DS3553();
    // Test_AT6558R();

    Test_GPS_Parse();
}

//!========================================================================================================================================================================
