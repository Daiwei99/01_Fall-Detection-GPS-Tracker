#ifndef __INT_QS100_H__
#define __INT_QS100_H__
#include "stm32f1xx_hal.h"
#include "gpio.h"
#include "usart.h"
#include <stdio.h>
#include "Com_Debug.h"
#include "Com_Delay.h"
#include <string.h>

#define AT_CMD_RESP_SIZE 128
#define AT_CMD_FULL_RESP_SIZE 512

#define AT_CMD_OK 0
#define AT_CMD_ERR_POWERON 1
#define AT_CMD_ERR_SIMST 2
#define AT_CMD_ERR_ATTACHMENT 3
#define AT_CMD_ERR_SOCKET 4
#define AT_CMD_ERR_CONNECT 5
#define AT_CMD_ERR_SEND 6



#define SERVER_IP "115.120.239.161"
#define SERVER_PORT 21052
/**
 * @brief 初始化--物联网芯片---QS100
 *
 */
void Int_QS100_Init(void);

/**
 * @brief 发送数据到--物联网芯片---QS100
 *
 * @param datas
 * @param len
 */
void Int_QS100_SendDatas(uint8_t *datas, uint16_t len);


void Int_QS100_LowPower_Enter(void);

void Int_QS100_LowPower_Exit(void);

#endif /* __INT_QS100_H__ */
