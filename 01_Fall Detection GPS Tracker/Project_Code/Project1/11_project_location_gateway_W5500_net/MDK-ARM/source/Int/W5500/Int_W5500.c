#include "Int_W5500.h"

uint8_t GATEWAY[4] = {192, 168, 48, 1};
uint8_t SUB[4] = {255, 255, 255, 0};
uint8_t MAC[6] = {110, 120, 130, 140, 150, 160};
uint8_t SIP[4] = {192, 168, 48, 211};
uint8_t SERVERIP[4] = {192, 168, 48, 41};

//!========================================================================================================================================================================

/**
 * @brief 复位W5500
 *
 */
void __Int_W5500_Reset(void)
{

    HAL_GPIO_WritePin(W5500_RST_GPIO_Port, W5500_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(3);

    HAL_GPIO_WritePin(W5500_RST_GPIO_Port, W5500_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(3);
}

//!========================================================================================================================================================================

//!========================================================================================================================================================================

/**
 * @brief 初始化W5500
 *
 */
void Int_W5500_Init(void)
{

    // 1. 复位
    __Int_W5500_Reset();

    // 2. 更新回调函数
    wizchip_update_callback();

    // 3. 寄存器配置
    setGAR(GATEWAY); // 设置网关

    setSUBR(SUB); // 设置子网掩码

    setSHAR(MAC); // 设置源MAC地址

    setSIPR(SIP); // 设置源IP地址

    HAL_Delay(1000);
}

//!========================================================================================================================================================================
/**
 * @brief 发送数据
 *
 * @param data
 * @param len
 */
void Int_W5500_SendData(uint8_t *data, uint16_t len)
{

    while (1)
    {
        // 获取Socket状态
        uint8_t sock_state = getSn_SR(SOCKERR_SOCKNUM);

        if (sock_state == SOCK_CLOSED)
        {
            // 创建客户端
            int8_t state =  socket(SOCKERR_SOCKNUM, Sn_MR_TCP, 8888, NULL); 
            if (state == SOCKERR_SOCKNUM)
            {
                printf("Create Socket Success\n");
                /* code */
            }else{
                printf("Create Socket Failed %d\n", state);
            }
            
            
            /* code */
        }
        if (sock_state == SOCK_INIT)
        {
            //  连接服务区
            int8_t state = connect(SOCKERR_SOCKNUM, SERVERIP, SERVER_PORT);

            if (state == SOCK_OK)
            {
                printf("Connect Server Success\n");
                /* code */
            }else{
                printf("Connect Server Failed %d\n", state);
            }
            
            /* code */
        }
        if (sock_state == SOCK_ESTABLISHED)
        {

            printf("Connect Server Success\n");
            break;
            /* code */
        }

        HAL_Delay(1000);
        /* code */
    }

    //  发送数据
    send(SOCKERR_SOCKNUM, data, len);
    printf("Send Data Success\n");

    //  关闭客户端
    close(SOCKERR_SOCKNUM);
    printf("Close Socket Success\n");
}

// 获取Socket状态
