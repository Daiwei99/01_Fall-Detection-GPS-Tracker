#include "Int_AT6558R.h"


/**
 * @brief 向AT6558R GPS模块发送数据
 * 
 * @param datas 数据指针
 * @param len 数据长度
 */
void Int_AT6558R_USART_SendDatas(uint8_t *tmp_cmd)
{

    uint8_t xor = tmp_cmd[0];
    for (uint8_t i = 1; i < strlen((char *)tmp_cmd); i++)
    {

        xor ^= tmp_cmd[i];
    }
    

    uint8_t cmd[100] = {0};

    //将指令字符串进行拼接 : $指令,值*校验和\r\n
    sprintf((char *)cmd, "$%s*%X\r\n", tmp_cmd,xor);

    HAL_UART_Transmit(&huart2, cmd, strlen((char *)cmd), 1000);
}

//!========================================================================================================================================================================

/**
 * @brief 初始化AT6558R GPS模块
 *
 */
void Int_AT6558R_Init(void)
{

    // 1. 初始化USART2
    //  MX_USART2_UART_Init();

    // 2. 初始化GPIO
    //  MX_GPIO_Init();

    // 3. AT6558R参数配置(STM32主控芯片向GPS芯片发送参数指令)
    // 设置串口通信波特率。CAS01: 1=9600bps , 5=115200bps
    Int_AT6558R_USART_SendDatas("PCAS01,1");

    // 设置定位更新率。 CAS02: 1000=更新率为 1Hz，每秒输出 1 个定位点
    Int_AT6558R_USART_SendDatas("PCAS02,1000");

    // 配置工作系统。 CAS04:1=GPS
    Int_AT6558R_USART_SendDatas("PCAS04,1");
}

//!========================================================================================================================================================================

/**
 * @brief 获取AT6558R GPS模块的GPS数据
 *
 *
 * @param gps GPS数据指针
 */
void Int_AT6558R_GetGps(uint8_t *gps)
{

    uint16_t len = 0;

    //USART变成接收数据: 检测空闲状态，检测到空闲状态就表示数据发完了，可以接收了
    HAL_UARTEx_ReceiveToIdle(&huart2, gps, 1000, &len, 1000);
}

//!========================================================================================================================================================================

void Int_AT6558R_LowPower_Enter(void){

    // 将使能开关关闭(低电平有效)，进入低功耗模式
    HAL_GPIO_WritePin(GPS_EN_GPIO_Port, GPS_EN_Pin, GPIO_PIN_RESET);
}

//!========================================================================================================================================================================


void Int_AT6558R_LowPower_Exit(void){

    // 将使能开关打开(高电平有效)，退出低功耗模式
    HAL_GPIO_WritePin(GPS_EN_GPIO_Port, GPS_EN_Pin, GPIO_PIN_SET);
}
