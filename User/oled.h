/**
  ******************************************************************************
  * @file    oled.h
  * @brief   0.96 寸 SSD1306 128x64 OLED 驱动 (软件 I2C, 支持中文)
  ******************************************************************************
  *
  *  硬件连接 (本板 H1 端子, 从左到右)
  *      H1-1  VCC  +3.3V
  *      H1-2  GND
  *      H1-3  PB8  -> SCL
  *      H1-4  PB9  -> SDA
  *
  *  字库
  *      英文/数字 : 8x16  (0x20~0x7E)
  *      汉字      : 16x16 (见 oled_font.c, 可直接往里加字)
  *
  *  文本按 UTF-8 解析: 英文字符占 8 像素宽, 汉字占 16 像素宽, 可混排。
  *  一行 64 像素高可放 4 行 16 像素高的文字。
  ******************************************************************************
  */

#ifndef __OLED_H
#define __OLED_H

#include "stm32f10x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- 引脚 ---- */
#define OLED_SCL_PORT       GPIOB
#define OLED_SCL_PIN        GPIO_Pin_8
#define OLED_SDA_PORT       GPIOB
#define OLED_SDA_PIN        GPIO_Pin_9
#define OLED_GPIO_CLK       RCC_APB2Periph_GPIOB

/* ---- I2C 地址: 多数模块 0x78, 少数 0x7A ---- */
#define OLED_I2C_ADDR       0x78

#define OLED_WIDTH          128
#define OLED_HEIGHT         64

/* ---- 字模尺寸 ---- */
#define OLED_ASCII_W        8
#define OLED_ASCII_H        16
#define OLED_CN_W           16
#define OLED_CN_H           16

/* ==========================================================================
 * 基础
 * ========================================================================== */

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_SetPixel(uint8_t x, uint8_t y, uint8_t on);

/* ==========================================================================
 * 文本 (UTF-8)
 * ========================================================================== */

void OLED_ShowChar16(uint8_t x, uint8_t y, char ch);            /* 单个 ASCII */
void OLED_ShowString16(uint8_t x, uint8_t y, const char *utf8); /* 中英混排   */
void OLED_ShowCN(uint8_t x, uint8_t y, const char *utf8);       /* 只画一个汉字 */

/* 计算字符串像素宽度 (用于居中/右对齐) */
uint8_t OLED_TextWidth16(const char *utf8);

/* ==========================================================================
 * 数值格式化 (只生成字符串, 不绘制)
 * ========================================================================== */

/* v 四舍五入到 decimals 位小数, 例: 1234.5f, 1 -> "1234.5" */
void OLED_FormatFloat(char *out, uint8_t out_size, float v, uint8_t decimals);

/* 整数转字符串 */
void OLED_FormatInt(char *out, uint8_t out_size, int32_t v);

/* 取显存指针 (离线截图/调试用) */
const uint8_t *OLED_GetBuffer(void);

/* 反色一个矩形区域 (用于"超重"高亮) */
void OLED_InvertRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h);

#ifdef __cplusplus
}
#endif

#endif /* __OLED_H */
