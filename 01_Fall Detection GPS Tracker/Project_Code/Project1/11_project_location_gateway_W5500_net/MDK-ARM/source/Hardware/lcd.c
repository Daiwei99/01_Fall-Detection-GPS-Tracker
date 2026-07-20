#include "lcd.h"
#include "lcd_font.h"
#include "string.h"
#include "gpio.h"
//======================================================================================================================================================================
/**
 * @brief 复位LCD
 *
 */
void LCD_Reset(void)
{

    // 拉低复位
    HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET);

    HAL_Delay(1);

    // 拉高复位结束
    HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET);

    HAL_Delay(1);
}

//!========================================================================================================================================================================

void LCD_BGOn(void)
{

    HAL_GPIO_WritePin(LCD_BG_GPIO_Port, LCD_BG_Pin, GPIO_PIN_SET);
}

//!========================================================================================================================================================================

/**
 * @brief 写入LCD命令
 *
 * @param cmd
 */
void LCD_WriteCmd(uint16_t cmd)
{

    // 写命令的地址: 0x6c000000
    uint16_t *cmd_ptr = (uint16_t *)0x6c000000;
    *cmd_ptr = cmd;
}

//!========================================================================================================================================================================

void LCD_WriteData(uint16_t data)
{

    // 写数据的地址: 0x6c000800
    uint16_t *data_ptr = (uint16_t *)0x6c000800;
    *data_ptr = data;
  
}

//!========================================================================================================================================================================

/**
 * @brief LCD - 初始配置(屏幕调校)
 *
 */
void LCD_Config(void)
{
    /* 1. 设置灰阶电压以调整TFT面板的伽马特性， 正校准。一般出厂就设置好了 */
    LCD_WriteCmd(0xE0);
    LCD_WriteData(0x00);
    LCD_WriteData(0x07);
    LCD_WriteData(0x10);
    LCD_WriteData(0x09);
    LCD_WriteData(0x17);
    LCD_WriteData(0x0B);
    LCD_WriteData(0x41);
    LCD_WriteData(0x89);
    LCD_WriteData(0x4B);
    LCD_WriteData(0x0A);
    LCD_WriteData(0x0C);
    LCD_WriteData(0x0E);
    LCD_WriteData(0x18);
    LCD_WriteData(0x1B);
    LCD_WriteData(0x0F);

    /* 2. 设置灰阶电压以调整TFT面板的伽马特性，负校准 */
    LCD_WriteCmd(0XE1);
    LCD_WriteData(0x00);
    LCD_WriteData(0x17);
    LCD_WriteData(0x1A);
    LCD_WriteData(0x04);
    LCD_WriteData(0x0E);
    LCD_WriteData(0x06);
    LCD_WriteData(0x2F);
    LCD_WriteData(0x45);
    LCD_WriteData(0x43);
    LCD_WriteData(0x02);
    LCD_WriteData(0x0A);
    LCD_WriteData(0x09);
    LCD_WriteData(0x32);
    LCD_WriteData(0x36);
    LCD_WriteData(0x0F);

    /* 3.  Adjust Control 3 (F7h)  */
    /*LCD_WriteCmd(0XF7);
   LCD_WriteData(0xA9);
   LCD_WriteData(0x51);
   LCD_WriteData(0x2C);
   LCD_WriteData(0x82);*/
    /* DSI write DCS command, use loose packet RGB 666 */

    /* 4. 电源控制1*/
    LCD_WriteCmd(0xC0);
    LCD_WriteData(0x11); /* 正伽马电压 */
    LCD_WriteData(0x09); /* 负伽马电压 */

    /* 5. 电源控制2 */
    LCD_WriteCmd(0xC1);
    LCD_WriteData(0x02);
    LCD_WriteData(0x03);

    /* 6. VCOM控制 */
    LCD_WriteCmd(0XC5);
    LCD_WriteData(0x00);
    LCD_WriteData(0x0A);
    LCD_WriteData(0x80);

    /* 7. Frame Rate Control (In Normal Mode/Full Colors) (B1h) */
    LCD_WriteCmd(0xB1);
    LCD_WriteData(0xB0);
    LCD_WriteData(0x11);

    /* 8.  Display Inversion Control (B4h) （正负电压反转，减少电磁干扰）*/
    LCD_WriteCmd(0xB4);
    LCD_WriteData(0x02);

    /* 9.  Display Function Control (B6h)  */
    LCD_WriteCmd(0xB6);
    LCD_WriteData(0x0A);
    LCD_WriteData(0xA2);

    /* 10. Entry Mode Set (B7h)  */
    LCD_WriteCmd(0xB7);
    LCD_WriteData(0xc6);

    /* 11. HS Lanes Control (BEh) */
    LCD_WriteCmd(0xBE);
    LCD_WriteData(0x00);
    LCD_WriteData(0x04);

    /* 12.  Interface Pixel Format (3Ah) */
    LCD_WriteCmd(0x3A);
    LCD_WriteData(0x55); /* 0x55 : 16 bits/pixel  */

    /* 13. Sleep Out (11h) 关闭休眠模式 */
    LCD_WriteCmd(0x11);

    /* 14. 设置屏幕方向和RGB */
    LCD_WriteCmd(0x36);
    LCD_WriteData(0x08);

    HAL_Delay(120);

    /* 14. display on */
    LCD_WriteCmd(0x29);
}
//!========================================================================================================================================================================

/**
 * @brief 初始化LCD
 *
 *
 */
void LCD_Init(void)
{


    // LCD复位
    LCD_Reset();

    // LCD基础配置(调教屏幕)
    LCD_Config();

    // LCD点亮背光
    LCD_BGOn();
}

//!========================================================================================================================================================================

/**
 * @brief 清除LCD屏幕
 *
 * 默认写入规则: 从屏幕的第一个像素从左至右，先跨列，后跨行
 *
 */
void LCD_ClearScreen(uint16_t bgcolor)
{

    // 写命令
    LCD_WriteCmd(0x2c);

    // 写数据
    // 屏幕像素：320 * 480

    for (uint32_t i = 0; i < 320 * 480; i++)
    {
        LCD_WriteData(bgcolor);
        /* code */
    }
}

//!========================================================================================================================================================================

/**
 * @brief 设置显示位置
 *
 * @param x
 * @param y
 * @param width
 * @param height
 */

void LDC_SetPosition(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{

    // 起始列
    LCD_WriteCmd(0x2a);
    LCD_WriteData((x >> 8) & 0xff);
    LCD_WriteData(x & 0xff);

    // 结束列
    LCD_WriteData(((x + width - 1) >> 8) & 0xff);
    LCD_WriteData((x + width - 1) & 0xff);

    // 设置页范围
    // 起始行
    LCD_WriteCmd(0x2b);
    LCD_WriteData((y >> 8) & 0xff);
    LCD_WriteData(y & 0xff);

    // 结束行
    LCD_WriteData(((y + height - 1) >> 8) & 0xff);
    LCD_WriteData((y + height - 1) & 0xff);
}
//!========================================================================================================================================================================

/**
 * @brief 显示小方块
 *
 * @param x
 * @param y
 * @param width
 * @param height
 * @param fcolor
 */
void LCD_DisplayPic(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t fcolor)
{

    // 显示小方块
    // 设置显示位置
    // 设置列范围 先发命令，再发数据
    // 设置显示位置
    LDC_SetPosition(x, y, width, height);

    // 发送显示数据
    // 发命令
    LCD_WriteCmd(0x2c);
    for (uint32_t i = 0; i < width * height; i++)
    {
        LCD_WriteData(fcolor);
    }
}

//!========================================================================================================================================================================

/**
 * @brief 显示字符
 *
 * @param x
 * @param y
 * @param width
 * @param height
 * @param fcolor
 * @param bgcolor
 */
void LCD_DisplayChar(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t fcolor, uint16_t bgcolor, uint8_t ch)
{

    // 设置显示位置
    LDC_SetPosition(x, y, width, height);

    // 发送命令
    LCD_WriteCmd(0x2c);

    uint8_t *ch_buff = (uint8_t *)ascii_3216[ch - 32]; /*"D",36*/

    for (uint32_t i = 0; i < 64; i++)
    {
        uint8_t ch = ch_buff[i];

        for (uint8_t i = 0; i < 8; i++)
        {
            // 从每个字节中取出每个位，
            if (ch & 0x01)
            {
                // 显示fcolor
                LCD_WriteData(fcolor);
                /* code */
            }
            else
            {

                // 显示bgcolor
                LCD_WriteData(bgcolor);
            }
            ch >>= 1;
            /* code */
        }
    }
}

//!========================================================================================================================================================================

/**
 * @brief 显示字符串
 *
 * @param x
 * @param y
 * @param width
 * @param height
 * @param fcolor
 * @param bgcolor
 */
void LCD_DisplayStr(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t fcolor, uint16_t bgcolor, uint8_t *str, uint16_t len)
{

    // 当前光标位置
    uint16_t cur_x = x;
    uint16_t cur_y = y;

    for (uint16_t i = 0; i < len; i++)
    {
        // 如果当前行剩余宽度不足以放下一个字符，则换行
        if (cur_x + width >= 320)
        {
            cur_x = 0;       // 跳到下一行第0列
            cur_y += height; // 行坐标下移一个字符高度
        }

        // 在当前位置显示一个字符
        LCD_DisplayChar(cur_x, cur_y, width, height, fcolor, bgcolor, str[i]);

        // 光标右移一个字符宽度，准备显示下一个字符
        cur_x += width;
    }
}

// void fun(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t fcolor, uint16_t bgcolor, uint8_t *str, uint16_t len){

//     for (uint16_t i = 0; i < len; i++)
//     {
//         uint8_t ch = str[i];

//         LCD_DisplayChar(x, y, width, height, fcolor, bgcolor, ch);
//         x += width;
//         /* code */
//     }

// }

/**
 * @brief 显示中文字符
 *
 * @param x
 * @param y
 * @param width
 * @param height
 * @param fcolor
 * @param bgcolor
 */
void LCD_DisplayZW(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t fcolor, uint16_t bgcolor)
{

    for (uint8_t i = 0; i < 3; i++)
    {

        // 取出字模
        uint8_t *zh_buff = (uint8_t *)zw_3232[i];

        // 设置显示位置
        LDC_SetPosition(x + width * i, y, width, height);

        // 发送命令
        LCD_WriteCmd(0x2c);

        // 发送显示数据
        for (uint16_t j = 0; j < 128; j++)
        {
            uint8_t ch = zh_buff[j];

            for (uint8_t k = 0; k < 8; k++)
            {
                /* code */

                if (ch & 0x01)
                {
                    LCD_WriteData(fcolor);
                    /* code */
                }
                else
                {
                    LCD_WriteData(bgcolor);
                }

                ch >>= 1;
            }

            /* code */
        }

        /* code */
    }
}
