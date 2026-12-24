/**
  ******************************************************************************
  * @file    app_oled.h
  * @brief   显示模块: 把称重/阈值模块的数据画到 0.96 寸 OLED 上
  ******************************************************************************
  *
  *  版面 (128x64, 四行 16 像素)
  *      重量            克/千克
  *      1234.5
  *      超重 / 不超重     <- 超重时整块反白
  *      TH 1000.0
  *
  *  这一层不做任何判定和计算, 只负责取数和显示。
  ******************************************************************************
  */

#ifndef __APP_OLED_H
#define __APP_OLED_H

#include "stm32f10x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void AppOled_Init(void);
void AppOled_Task(uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* __APP_OLED_H */
