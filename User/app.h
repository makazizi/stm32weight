/**
  ******************************************************************************
  * @file    app.h
  * @brief   调度层: 1ms 时基 + 时间片循环
  ******************************************************************************
  *
  *  这里只做两件事: 维护毫秒时基, 依次调用各模块的 Task。
  *  具体功能都在 app_hx711 / app_key / app_thresh / app_oled 里。
  ******************************************************************************
  */

#ifndef __APP_H
#define __APP_H

#include "stm32f10x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* SysTick 中断里调用, 1ms 一次 */
void        App_Tick(void);

/* 毫秒时基 */
uint32_t    App_Millis(void);

/* 调度器主循环, 内部空闲时 __WFI() 休眠, 不返回 */
void        App_Run(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_H */
