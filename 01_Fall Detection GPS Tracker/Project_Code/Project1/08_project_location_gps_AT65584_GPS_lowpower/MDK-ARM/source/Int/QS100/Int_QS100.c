#include "Int_QS100.h"

// 一段数据的缓冲区
uint8_t AT_cmd_resp[AT_CMD_RESP_SIZE] = {0};
uint16_t rec_cmd_resp_len = 0;

// 完成的数据缓冲区
uint8_t AT_cmd_resp_full[AT_CMD_FULL_RESP_SIZE] = {0};
uint16_t rec_cmd_resp_full_len = 0;

//!========================================================================================================================================================================

/**
 * @brief 唤醒QS100芯片
 *
 */
void __Int_QS100_Wkup(void)
{

    // 高电平
    HAL_GPIO_WritePin(QS100_WKUP_GPIO_Port, QS100_WKUP_Pin, GPIO_PIN_SET);
    HAL_Delay(3);

    // 低电平
    HAL_GPIO_WritePin(QS100_WKUP_GPIO_Port, QS100_WKUP_Pin, GPIO_PIN_RESET);
    HAL_Delay(3);
}

//!========================================================================================================================================================================

/**
 * @brief 软复位QS100芯片(发送AT指令，让QS100进行复位操作)
 *
 */
uint8_t __Int_QS100_ATCmd_SoftReset(void)
{

    uint8_t *AT_Cmd = "AT+RB\r\n";

    // 发送AT指令数据
    HAL_UART_Transmit(&huart3, AT_Cmd, strlen((char *)AT_Cmd), 1000);

    // 将大的缓冲区中的数据清空，准备接收新的数据
    memset(AT_cmd_resp_full, 0, AT_CMD_FULL_RESP_SIZE);
    rec_cmd_resp_full_len = 0;

    while (1)
    {

        // 循环接收QS100芯片返回的响应结果
        HAL_UARTEx_ReceiveToIdle(&huart3, AT_cmd_resp, AT_CMD_RESP_SIZE, &rec_cmd_resp_len, 1000);

        if (rec_cmd_resp_len > 0)
        {

            // 接收到一段响应内容，将这一段存放到大的缓冲区中
            memcpy(&AT_cmd_resp_full[rec_cmd_resp_full_len], AT_cmd_resp, rec_cmd_resp_len);
            rec_cmd_resp_full_len += rec_cmd_resp_len;

            
            // Debug_Printf("rec_cmd_resp: %s\n", AT_cmd_resp);
            

            // 清空一段数据的缓冲区
            memset(AT_cmd_resp, 0, AT_CMD_RESP_SIZE);
            rec_cmd_resp_len = 0;

            // 判断当前是否复位成功
            if (strstr((char *)AT_cmd_resp_full, "POWERON") != NULL)
            {

                if (strstr((char *)AT_cmd_resp_full, "POWERON:2") != NULL)
                {
                    // 上电正确,判断SIM卡状态

                    if (strstr((char *)AT_cmd_resp_full, "SIMST") != NULL)
                    {
                        // 判断是否接收到SIM卡状态为正常
                        if (strstr((char *)AT_cmd_resp_full, "SIMST:1") != NULL)
                        {
                            // SIM卡状态为正常
                            return AT_CMD_OK;
                            /* code */
                        }
                        else
                        {
                            // SIM卡状态为异常
                            return AT_CMD_ERR_SIMST;
                        }
                    }
                    /* code */
                }
                else
                {
                    // 上电错误
                    return AT_CMD_ERR_POWERON;
                    /* code */
                }

                /* code */
            }

            /* code */
        }
        /* code */
    }
}

//!========================================================================================================================================================================

/**
 * @brief 初始化--物联网芯片---QS100
 *
 */
void Int_QS100_Init(void)
{

    // 1. 初始化USART3
    //  MX_USART3_UART_Init();

    // 2. 初始化GPIO
    //  MX_GPIO_Init();

    // 3. 唤醒QS100芯片
    // Debug_Printf("QS100 Wakeup...\n");
    __Int_QS100_Wkup();
    // Debug_Printf("QS100 Wakeup Success...\n");

    // 4. 软复位QS100芯片(发送AT指令，让QS100进行复位操作)
    uint8_t try_cnt = 10; // 重试次数

    while (try_cnt)
    {
        Debug_Printf("000000000000000000\n");
        uint8_t status = __Int_QS100_ATCmd_SoftReset();
        Debug_Printf("2222222222222222222\n");
        if (status == AT_CMD_OK)
        {
            Debug_Printf("resp success = %s\n", AT_cmd_resp_full);
            break;
            /* code */
        }
        else
        {
            Debug_Printf("resp error = %s\n", AT_cmd_resp_full);
        }

        try_cnt--;
        /* code */
    }
    if (try_cnt == 0)
    {
        Debug_Printf("QS100 Soft Reset Failed...\n");
        return;
        /* code */
    }
    Debug_Printf("QS100 Soft Reset Success...\n");
}

//!========================================================================================================================================================================

/**
 * @brief 附着移动网络---AT指令-----附着
 *
 */
uint8_t __Int_QS100_ATCmd_Attachment(void)
{

    uint8_t *AT_Cmd = "AT+CGATT?\r\n";

    // 发送AT指令数据
    HAL_UART_Transmit(&huart3, AT_Cmd, strlen((char *)AT_Cmd), 1000);

    // 将大的缓冲区中的数据清空，准备接收新的数据
    memset(AT_cmd_resp_full, 0, AT_CMD_FULL_RESP_SIZE);
    rec_cmd_resp_full_len = 0;

    while (1)
    {
        // 循环接收QS100芯片返回的响应结果
        HAL_UARTEx_ReceiveToIdle(&huart3, AT_cmd_resp, AT_CMD_RESP_SIZE, &rec_cmd_resp_len, 1000);

        if (rec_cmd_resp_len > 0)
        {

            // 接收到一段响应内容，将这一段存放到大的缓冲区中
            memcpy(&AT_cmd_resp_full[rec_cmd_resp_full_len], AT_cmd_resp, rec_cmd_resp_len);
            rec_cmd_resp_full_len += rec_cmd_resp_len;

            // 清空一段数据的缓冲区
            memset(AT_cmd_resp, 0, AT_CMD_RESP_SIZE);
            rec_cmd_resp_len = 0;

            // 判断当前是否附着成功
            if (strstr((char *)AT_cmd_resp_full, "OK") != NULL)
            {
                if (strstr((char *)AT_cmd_resp_full, "+CGATT:1") != NULL)
                {
                    // 附着正确

                    return AT_CMD_OK;
                    /* code */
                }
                else
                {
                    // 附着错误
                    return AT_CMD_ERR_ATTACHMENT;
                    /* code */
                }

                /* code */
            }

            /* code */
        }
        /* code */
    }
}

//!========================================================================================================================================================================

/**
 * @brief 创建网络客户端 Socket(插头)---AT指令-----创建Socket
 *
 */
uint8_t __Int_QS100_ATCmd_CreateSocket(void)
{

    //+NSOCR=<type>,<protocol>,<listenport>[,<receivecontrol>,[af_type]]
    // type: DGRAM 数据包（65535 64k ） 打包成包发送   发送速度快，数据不安全，不可靠
    //     : STREAM 数据流  一个数据一个数据发送  发送速度慢，数据安全，可靠

    // protocol: DGRAM (UDP: 17)
    //         : STREAM (TCP: 6)

    // listenport: 客户端端口

    //<receive control>:1 表示指定 socket_id 接收传入的下行消息，默认值。
    //                 : 0 表示指定 socket_id 忽略传入的下行消息。

    uint8_t *AT_Cmd = "AT+NSOCR=STREAM,6,10005,1\r\n";

    // 发送AT指令数据
    HAL_UART_Transmit(&huart3, AT_Cmd, strlen((char *)AT_Cmd), 1000);

    // 将大的缓冲区中的数据清空，准备接收新的数据
    memset(AT_cmd_resp_full, 0, AT_CMD_FULL_RESP_SIZE);
    rec_cmd_resp_full_len = 0;

    while (1)
    {
        // 循环接收QS100芯片返回的响应结果
        HAL_UARTEx_ReceiveToIdle(&huart3, AT_cmd_resp, AT_CMD_RESP_SIZE, &rec_cmd_resp_len, 1000);

        if (rec_cmd_resp_len > 0)
        {

            // 接收到一段响应内容，将这一段存放到大的缓冲区中
            memcpy(&AT_cmd_resp_full[rec_cmd_resp_full_len], AT_cmd_resp, rec_cmd_resp_len);
            rec_cmd_resp_full_len += rec_cmd_resp_len;

            // 清空一段数据的缓冲区
            memset(AT_cmd_resp, 0, AT_CMD_RESP_SIZE);
            rec_cmd_resp_len = 0;

            // 判断当前是否创建Socket成功
            if (strstr((char *)AT_cmd_resp_full, "OK") != NULL)
            {

                // 创建Socket成功
                return AT_CMD_OK;
                /* code */

                /* code */
            }
            // 判断当前是否创建Socket失败
            if (strstr((char *)AT_cmd_resp_full, "ERROR") != NULL)
            {

                // 创建Socket失败
                return AT_CMD_ERR_SOCKET;
                /* code */

                /* code */
            }

            /* code */
        }
        /* code */
    }
}

//!========================================================================================================================================================================

/**
 * @brief 连接网络服务器(插头)---AT指令-----连接服务器
 *
 */
uint8_t __Int_QS100_ATCmd_ConnectServer(uint8_t socket_id)
{

    //+NSOCO=<socket>,<remote_addr>,<remote_port>
    //<socket>：客户端编号
    //<remote_addr>：服务器 IP 地址。
    //<remote_port>：服务器端口号，范围在[0,65535]。

    const char *at_tmp_cmd = "AT+NSOCO=%d,%s,%d\r\n";

    uint8_t AT_Cmd[100] = {0};
    sprintf((char *)AT_Cmd, at_tmp_cmd, socket_id, SERVER_IP, SERVER_PORT);

    // 发送AT指令数据
    HAL_UART_Transmit(&huart3, AT_Cmd, strlen((char *)AT_Cmd), 1000);

    // 将大的缓冲区中的数据清空，准备接收新的数据
    memset(AT_cmd_resp_full, 0, AT_CMD_FULL_RESP_SIZE);
    rec_cmd_resp_full_len = 0;

    while (1)
    {
        // 循环接收QS100芯片返回的响应结果
        HAL_UARTEx_ReceiveToIdle(&huart3, AT_cmd_resp, AT_CMD_RESP_SIZE, &rec_cmd_resp_len, 1000);

        if (rec_cmd_resp_len > 0)
        {

            // 接收到一段响应内容，将这一段存放到大的缓冲区中
            memcpy(&AT_cmd_resp_full[rec_cmd_resp_full_len], AT_cmd_resp, rec_cmd_resp_len);
            rec_cmd_resp_full_len += rec_cmd_resp_len;

            // 清空一段数据的缓冲区
            memset(AT_cmd_resp, 0, AT_CMD_RESP_SIZE);
            rec_cmd_resp_len = 0;

            // 判断当前是否连接服务器成功
            if (strstr((char *)AT_cmd_resp_full, "OK") != NULL)
            {

                // 连接服务器成功
                return AT_CMD_OK;
                /* code */

                /* code */
            }
            // 判断当前是否连接服务器失败
            if (strstr((char *)AT_cmd_resp_full, "ERROR") != NULL)
            {

                // 连接服务器失败
                return AT_CMD_ERR_CONNECT;
                /* code */

                /* code */
            }

            /* code */
        }
        /* code */
    }
}

//!========================================================================================================================================================================

/**
 * @brief 关闭Socket---AT指令-----关闭Socket  释放资源
 *
 */
uint8_t __Int_QS100_ATCmd_CloseSocket(uint8_t socket_id)
{

    const char *at_tmp_cmd = "AT+NSOCL=%d\r\n";

    uint8_t AT_Cmd[100] = {0};
    sprintf((char *)AT_Cmd, at_tmp_cmd, socket_id);

    // 发送AT指令数据
    HAL_UART_Transmit(&huart3, AT_Cmd, strlen((char *)AT_Cmd), 1000);

    // 将大的缓冲区中的数据清空，准备接收新的数据
    memset(AT_cmd_resp_full, 0, AT_CMD_FULL_RESP_SIZE);
    rec_cmd_resp_full_len = 0;

    while (1)
    {
        // 循环接收QS100芯片返回的响应结果
        HAL_UARTEx_ReceiveToIdle(&huart3, AT_cmd_resp, AT_CMD_RESP_SIZE, &rec_cmd_resp_len, 1000);

        if (rec_cmd_resp_len > 0)
        {

            // 接收到一段响应内容，将这一段存放到大的缓冲区中
            memcpy(&AT_cmd_resp_full[rec_cmd_resp_full_len], AT_cmd_resp, rec_cmd_resp_len);
            rec_cmd_resp_full_len += rec_cmd_resp_len;

            // 清空一段数据的缓冲区
            memset(AT_cmd_resp, 0, AT_CMD_RESP_SIZE);
            rec_cmd_resp_len = 0;

            // 判断当前是否关闭Socket成功
            if (strstr((char *)AT_cmd_resp_full, "OK") != NULL)
            {

                // 关闭Socket成功
                return AT_CMD_OK;
                /* code */

                /* code */
            }
            // 判断当前是否关闭Socket失败
            if (strstr((char *)AT_cmd_resp_full, "ERROR") != NULL)
            {

                // 关闭Socket失败
                return AT_CMD_ERR_SOCKET;
                /* code */

                /* code */
            }

            /* code */
        }
        /* code */
    }
}
//!========================================================================================================================================================================

/**
 * @brief 发送数据---AT指令-----发送数据
 *
 */
uint8_t __Int_QS100_ATCmd_SendData(uint8_t socket_id, uint8_t *data, uint16_t len)
{

    //+NSOSD=<socket>,<length>,<data>[,<flag>[,<sequence>]]

    uint8_t hex_data[len * 2 + 1];
    memset(hex_data, 0, len * 2 + 1);

    for (uint16_t i = 0; i < len; i++)
    {
        sprintf((char *)&hex_data[i * 2], "%02x", data[i]);
        /* code */
    }

    const char *at_tmp_cmd = "AT+NSOSD=%d,%d,%s\r\n";

    uint8_t AT_Cmd[2000] = {0};
    // 将socket_id, len, hex_data三个数据段按照at_tmp_cmd
    sprintf((char *)AT_Cmd, at_tmp_cmd, socket_id, len, hex_data);

    // 发送AT指令数据
    HAL_UART_Transmit(&huart3, AT_Cmd, strlen((char *)AT_Cmd), 1000);

    // 将大的缓冲区中的数据清空，准备接收新的数据
    memset(AT_cmd_resp_full, 0, AT_CMD_FULL_RESP_SIZE);
    rec_cmd_resp_full_len = 0;

    while (1)
    {
        // 循环接收QS100芯片返回的响应结果
        HAL_UARTEx_ReceiveToIdle(&huart3, AT_cmd_resp, AT_CMD_RESP_SIZE, &rec_cmd_resp_len, 1000);

        if (rec_cmd_resp_len > 0)
        {

            // 接收到一段响应内容，将这一段存放到大的缓冲区中
            memcpy(&AT_cmd_resp_full[rec_cmd_resp_full_len], AT_cmd_resp, rec_cmd_resp_len);
            rec_cmd_resp_full_len += rec_cmd_resp_len;

            // 清空一段数据的缓冲区
            memset(AT_cmd_resp, 0, AT_CMD_RESP_SIZE);
            rec_cmd_resp_len = 0;

            // 判断当前是否发送数据成功
            if (strstr((char *)AT_cmd_resp_full, "OK") != NULL)
            {

                // 发送数据成功
                return AT_CMD_OK;
                /* code */

                /* code */
            }
            // 判断当前是否发送数据失败
            if (strstr((char *)AT_cmd_resp_full, "ERROR") != NULL)
            {

                // 发送数据失败
                return AT_CMD_ERR_SEND;
                /* code */

                /* code */
            }

            /* code */
        }
        /* code */
    }
}
//!========================================================================================================================================================================

/**
 * @brief 发送数据到--物联网芯片---QS100
 *
 * @param datas
 * @param len
 */
void Int_QS100_SendDatas(uint8_t *data, uint16_t len)
{

    // 1. 附着移动网络
    uint8_t tyr_cnt = 15;
    while (tyr_cnt)
    {

        Debug_Printf("QS100 Attachment Ing Net...\n");
        uint8_t status = __Int_QS100_ATCmd_Attachment();
        if (status == AT_CMD_OK)
        {
            break;
        }
        HAL_Delay(1000);
        tyr_cnt--;

        /* code */
    }
    if (tyr_cnt == 0)
    {
        Debug_Printf("QS100 Attachment Failed...\n");
        return;
        /* code */
    }
    Debug_Printf("QS100 Attachment Success...\n");

    // 2. 创建网络客户端 Socket(插头)
    // +XSOPEN  =>
    tyr_cnt = 15;
    uint8_t socket_id = 0;
    while (tyr_cnt)
    {

        Debug_Printf("QS100 Create Socket Ing Net...\n");
        uint8_t status = __Int_QS100_ATCmd_CreateSocket();
        if (status == AT_CMD_OK)
        {
            // 从大的缓冲区中提取客户端编号
            socket_id = strrchr((char *)AT_cmd_resp_full, ':')[1] - '0';
            Debug_Printf("Socket ID: %d\n", socket_id);
            break;
        }
        HAL_Delay(1000);
        tyr_cnt--;

        /* code */
    }
    if (tyr_cnt == 0)
    {
        Debug_Printf("QS100 Create Socket Failed...\n");
        return;
        /* code */
    }
    Debug_Printf("QS100 Create Socket Success...\n");

    // 3. 连接网络服务器 ： IP，Port
    tyr_cnt = 15;
    while (tyr_cnt)
    {

        Debug_Printf("QS100 Connect Server Ing Net...\n");
        uint8_t status = __Int_QS100_ATCmd_ConnectServer(socket_id);
        if (status == AT_CMD_OK)
        {
            break;
        }
        HAL_Delay(1000);
        tyr_cnt--;

        /* code */
    }
    if (tyr_cnt == 0)
    {
        Debug_Printf("QS100 Connect Server Failed...\n");
        return;
        /* code */
    }
    Debug_Printf("QS100 Connect Server Success...\n");

    // 4. 发送数据到网络服务器
    __Int_QS100_ATCmd_SendData(socket_id, data, len);
    Debug_Printf("QS100 Send Data Success...\n");

    // 5. 释放资源
    __Int_QS100_ATCmd_CloseSocket(socket_id);
    Debug_Printf("QS100 Close Socket Success...\n");
}

//!========================================================================================================================================================================

/**
 * @brief 进入低功耗模式--AT指令-----低功耗模式
 *
 */
uint8_t __Int_QS100_ATCmd_LowPower(void)
{

    //+NSOCR=<type>,<protocol>,<listenport>[,<receivecontrol>,[af_type]]
    // type: DGRAM 数据包（65535 64k ） 打包成包发送   发送速度快，数据不安全，不可靠
    //     : STREAM 数据流  一个数据一个数据发送  发送速度慢，数据安全，可靠

    // protocol: DGRAM (UDP: 17)
    //         : STREAM (TCP: 6)

    // listenport: 客户端端口

    //<receive control>:1 表示指定 socket_id 接收传入的下行消息，默认值。
    //                 : 0 表示指定 socket_id 忽略传入的下行消息。

    uint8_t *AT_Cmd = "AT+FASTOFF=?\r\n";

    // 发送AT指令数据
    HAL_UART_Transmit(&huart3, AT_Cmd, strlen((char *)AT_Cmd), 1000);

    // 将大的缓冲区中的数据清空，准备接收新的数据
    memset(AT_cmd_resp_full, 0, AT_CMD_FULL_RESP_SIZE);
    rec_cmd_resp_full_len = 0;

    while (1)
    {
        // 循环接收QS100芯片返回的响应结果
        HAL_UARTEx_ReceiveToIdle(&huart3, AT_cmd_resp, AT_CMD_RESP_SIZE, &rec_cmd_resp_len, 1000);

        if (rec_cmd_resp_len > 0)
        {

            // 接收到一段响应内容，将这一段存放到大的缓冲区中
            memcpy(&AT_cmd_resp_full[rec_cmd_resp_full_len], AT_cmd_resp, rec_cmd_resp_len);
            rec_cmd_resp_full_len += rec_cmd_resp_len;

            // 清空一段数据的缓冲区
            memset(AT_cmd_resp, 0, AT_CMD_RESP_SIZE);
            rec_cmd_resp_len = 0;

            // 判断当前是否进入低功耗模式成功
            if (strstr((char *)AT_cmd_resp_full, "OK") != NULL)
            {

                // 进入低功耗模式成功
                return AT_CMD_OK;
                /* code */

                /* code */
            }

            /* code */
        }
        /* code */
    }
}

//!========================================================================================================================================================================

void Int_QS100_LowPower_Enter(void)
{

    __Int_QS100_ATCmd_LowPower();
}

//!========================================================================================================================================================================

void Int_QS100_LowPower_Exit(void)
{

    __Int_QS100_Wkup();
}
