#ifndef __LCD_H__
#define __LCD_H__
#include "stdint.h"

// #include "lcd_font.h"

// 常见颜色
#define WHITE 0XFFFF
#define BLACK 0X0000
#define BLUE 0X001F
#define BRED 0XF81F
#define GRED 0XFFE0
#define GBLUE 0X07FF
#define RED 0XF800
#define MAGENTA 0XF81F
#define GREEN 0X07E0
#define CYAN 0X7FFF
#define YELLOW 0XFFE0
#define BROWN 0XBC40 // 棕色
#define BRRED 0XFC07 // 棕红色
#define GRAY 0X8430  // 灰色
#define COLOR_BG 0x0000      // 背景黑
#define COLOR_MAIN 0x1C9F    // 科技蓝（需精确计算）
#define COLOR_SUCCESS 0x8A9F // 薄荷绿
#define COLOR_WARN 0xFDC0    // 活力橙
#define COLOR_ORANGE 0xFD20  // 烈焰橙
#define COLOR_SKY_BLUE 0x867D // 天湖蓝
#define COLOR_PURPLE 0x9C19   // 紫罗兰
#define COLOR_PURPLE1 0x8010
#define COLOR_PURPLE2 0xF81F
#define COLOR_PURPLE3 0xB3D9
#define COLOR_PURPLE4 0x600C

void LCD_Init(void);

void LCD_ClearScreen(uint16_t bgcolor);

void LCD_DisplayPic(uint16_t x,uint16_t y,uint16_t width,uint16_t height,uint16_t fcolor);

void LCD_DisplayChar(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t fcolor, uint16_t bgcolor,uint8_t ch);

void LCD_DisplayStr(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t fcolor, uint16_t bgcolor, uint8_t *str,uint16_t len);

void LCD_DisplayZW(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t fcolor, uint16_t bgcolor);

#endif /* __LCD_H__ */


