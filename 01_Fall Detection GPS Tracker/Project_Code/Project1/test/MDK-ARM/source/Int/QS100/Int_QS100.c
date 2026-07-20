#include "Int_QS100.h"

uint8_t at_cmd_resp[AT_CMD_RESP_SIZE];
uint16_t at_cmd_resp_len = 0;

uint8_t at_cmd_resp_full[AT_CMD_FULL_RESP_SIZE];
uint16_t at_cmd_resp_full_len = 0;

//!========================================================================================================================================================================

void __Int_QS100_Wkup(void)
{

    HAL_GPIO_WritePin(QS100_WKUP_GPIO_Port, QS100_WKUP_Pin, GPIO_PIN_SET);
    HAL_Delay(3);

    HAL_GPIO_WritePin(QS100_WKUP_GPIO_Port, QS100_WKUP_Pin, GPIO_PIN_RESET);
    HAL_Delay(3);
}

//!========================================================================================================================================================================

uint8_t __Int_QS100_ATCmd_SoftReset(void)
{

    uint8_t *at_cmd = "AT+RB\r\n";

    HAL_UART_Transmit(&huart3, at_cmd, strlen((char *)at_cmd), HAL_MAX_DELAY);

    memset(at_cmd_resp_full, 0, AT_CMD_FULL_RESP_SIZE);
    at_cmd_resp_full_len = 0;

    while (1)
    {
        HAL_UARTEx_ReceiveToIdle(&huart3, at_cmd_resp, AT_CMD_RESP_SIZE, &at_cmd_resp_len, 1000);

        if (at_cmd_resp_len > 0)
        {
            memcpy(&at_cmd_resp_full[at_cmd_resp_full_len], at_cmd_resp, at_cmd_resp_len);
            at_cmd_resp_full_len += at_cmd_resp_len;

            memset(at_cmd_resp, 0, AT_CMD_RESP_SIZE);
            at_cmd_resp_len = 0;

            if (strstr((char *)at_cmd_resp_full, "POWERON") != NULL)
            {
                if (strstr((char *)at_cmd_resp_full, "POWERON:2") != NULL)
                {

                    if (strstr((char *)at_cmd_resp_full, "SIMST") != NULL)
                    {
                        if (strstr((char *)at_cmd_resp_full, "SIMST:1") != NULL)
                        {
                            return AT_CMD_OK;
                        }
                        else
                        {
                            return AT_CMD_ERR_SIMST;
                        }
                    }
                }
                else
                {
                    return AT_CMD_ERR_POWERON;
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

    __Int_QS100_Wkup();
}

//!========================================================================================================================================================================

uint8_t __Int_QS100_ATCmd_Attachment(void)
{

    uint8_t *AT_Cmd = "AT+CGATT?\r\n";

    HAL_UART_Transmit(&huart3,AT_Cmd,strlen((char *)AT_Cmd),HAL_MAX_DELAY);

    
}

//!========================================================================================================================================================================

/**
 * @brief 发送数据到--物联网芯片---QS100
 *
 * @param datas
 * @param len
 */
void Int_QS100_SendDatas(uint8_t *datas, uint16_t len)
{
}
