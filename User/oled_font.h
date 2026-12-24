/**
  ******************************************************************************
  * @file    oled_font.h
  * @brief   OLED 字库: 8x16 ASCII + 16x16 汉字
  ******************************************************************************
  *
  *  ASCII : 8x16, 覆盖 0x20~0x7E 共 95 个字符, 每字符 16 字节
  *  汉字  : 16x16, 每字 32 字节
  *          排列方式: 前 16 字节 = 上半页(第 0~7 行) 的 16 列
  *                    后 16 字节 = 下半页(第 8~15 行) 的 16 列
  *          每字节 bit0 在最上面一行
  ******************************************************************************
  */

#ifndef __OLED_FONT_H
#define __OLED_FONT_H

#include <stdint.h>

#define OLED_CN_COUNT   11

typedef struct
{
    char    index[4];      /* UTF-8 三字节 + 结束符 */
    uint8_t data[32];      /* 16x16 点阵           */
} OLED_CNCell;

extern const uint8_t   OLED_ASCII8x16[95][16];
extern const OLED_CNCell OLED_CN16x16[OLED_CN_COUNT];

/* 按 UTF-8 字符串查汉字字模, 找不到返回 0 */
const uint8_t *OLED_FontFindCN(const char *utf8);

#endif /* __OLED_FONT_H */
