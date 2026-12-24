/**
  ******************************************************************************
  * @file    app_key.h
  * @brief   按键应用模块: 扫描 + 功能分发
  ******************************************************************************
  *
  *  key.c 只管"哪个键按了、按了多久", 这一层决定"按了要干什么"。
  *
  *      K1 单击 : 校准 (空秤记为 0 点)   -> AppHx711_CalibrateZero()
  *      K2 单击 : 单位切换               -> AppHx711_ToggleUnit()
  *      K3 单击 : 去皮                   -> AppHx711_Tare()
  *      K4 单击 : 阈值 +50               -> AppThresh_StepUp()
  *      K4 长按 : 阈值 -50, 之后每秒再减 50 -> AppThresh_StepDown()
  ******************************************************************************
  */

#ifndef __APP_KEY_H
#define __APP_KEY_H

#include "stm32f10x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void AppKey_Init(void);
void AppKey_Task(uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* __APP_KEY_H */
