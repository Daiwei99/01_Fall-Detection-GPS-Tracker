#include "Int_DS3553.h"


/**
 * @brief 向DS3553计步器芯片写入数据
 * 
 * @param men_addr 寄存器地址
 * @param data 数据
 */
void __Int_DS3553_I2C_WriteData(uint16_t men_addr,uint8_t data)
{

    //拉低片选引脚
    HAL_GPIO_WritePin(DS3552_CS_GPIO_Port, DS3552_CS_Pin, GPIO_PIN_RESET);

    //延时5ms
    HAL_Delay(5);

    //写入数据
    HAL_I2C_Mem_Write(&hi2c1, DS3553_I2C_ADDR_W, men_addr, I2C_MEMADD_SIZE_8BIT, (uint8_t *)&data, 1, 1000);

    //拉高片选引脚
    HAL_GPIO_WritePin(DS3552_CS_GPIO_Port, DS3552_CS_Pin, GPIO_PIN_SET);

    //延时12ms
    HAL_Delay(12);
}

//!========================================================================================================================================================================

/**
 * @brief 从DS3553计步器芯片读取数据
 *
 * @param men_addr 寄存器地址
 * @return uint8_t 数据
 */
uint8_t __Int_DS3553_I2C_ReadData(uint16_t men_addr)
{
    uint8_t data = 0;

    // 拉低片选引脚
    HAL_GPIO_WritePin(DS3552_CS_GPIO_Port, DS3552_CS_Pin, GPIO_PIN_RESET);

    // 延时5ms
    HAL_Delay(5);

    // 读取数据
    HAL_I2C_Mem_Read(&hi2c1, DS3553_I2C_ADDR_R, men_addr, I2C_MEMADD_SIZE_8BIT,(uint8_t *)&data,1,1000);

    // 拉高片选引脚
    HAL_GPIO_WritePin(DS3552_CS_GPIO_Port, DS3552_CS_Pin, GPIO_PIN_SET);

    // 延时12ms
    HAL_Delay(12);

    return data;
}

//!========================================================================================================================================================================


/**
 * @brief 初始化DS3553计步器芯片
 *
 */
void Int_DS3553_Init(void){


    //1. 将DS3553芯片的通信协议初始化
    // MX_I2C1_Init();

    //2. 将DS3553的引脚初始化
    // MX_GPIO_Init();

    //获取DS3553芯片的ID，验证I2C通信的正确性
    // uint8_t id = __Int_DS3553_I2C_ReadData(REG_ADDR_ID);
    // printf("id: %d\n", id);

    // 3. 将DS3553的寄存器进行初始化
    // USER_SER:
    // uint8_t reg_val = 0x18;
    // pulse_en：1
    // reg_val &= ~(1 << 4);
    // // pedo[1]: 1
    // reg_val |= (1 << 1);


    __Int_DS3553_I2C_WriteData(REG_ADDR_USER_SET, 0x02);
}

//!========================================================================================================================================================================


/**
 * @brief 获取DS3553计步器芯片的计步次数
 *
 * @return uint32_t 计步次数
 */
uint32_t Int_DS3553_GetStepCount(void){

    uint8_t step_l = __Int_DS3553_I2C_ReadData(REG_ADDR_CNT_L);
    uint8_t step_m = __Int_DS3553_I2C_ReadData(REG_ADDR_CNT_M);
    uint8_t step_h = __Int_DS3553_I2C_ReadData(REG_ADDR_CNT_H);

    return (uint32_t)step_l | (uint32_t)step_m << 8 | (uint32_t)step_h << 16;
}
