/**
  ******************************************************************************
  * @file    app_hx711.h
  * @brief   称重模块: HX711 采样、数字滤波、零点/去皮/单位、稳定判定
  ******************************************************************************
  *
  *  这一层不碰 GPIO, 也不碰屏幕, 只负责"把重量算准、算稳"。
  *  底层时序在 hx711.c 里, 显示在 app_oled.c 里。
  *
  *  用法
  *      AppHx711_Init();              开机初始化一次
  *      AppHx711_Task(now_ms);        调度器每轮调用, 内部自己按 20ms 采样
  *      float g = AppHx711_GetWeightG();
  *
  ******************************************************************************
  */

#ifndef __APP_HX711_H
#define __APP_HX711_H

#include "stm32f10x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化 (内部会调用 hx711.c 的 HX711_Init) */
void    AppHx711_Init(void);

/* 周期任务: 由调度器传入当前毫秒数, 内部按 SAMPLE_PERIOD_MS 决定是否采样 */
void    AppHx711_Task(uint32_t now_ms);

/* ---- 结果 ---- */

/* 当前重量, 单位克 (已去皮, 已滤波, 已做显示稳定) */
float   AppHx711_GetWeightG(void);

/* 当前重量, 按用户选的单位 (克或千克) */
float   AppHx711_GetWeightInUnit(void);

/* 滤波后的 HX711 原始值 (调试用) */
int32_t AppHx711_GetRaw(void);

/* 1 = 模块在线, 0 = 读不到数据 */
uint8_t AppHx711_IsOnline(void);

/* 1 = 读数已稳定(显示锁定中) */
uint8_t AppHx711_IsStable(void);

/* ---- 操作 ---- */

/* 校准: 把此刻的原始值记为 0 点 (空秤时按) */
void    AppHx711_CalibrateZero(void);

/* 去皮: 以当前重量为显示零点 (放容器后按) */
void    AppHx711_Tare(void);

/* 单位切换 克 <-> 千克 */
void    AppHx711_ToggleUnit(void);

/* 1 = 当前是千克 */
uint8_t AppHx711_IsUnitKg(void);

/* ---- 标定参数 ---- */

/* 1 克对应多少个 HX711 计数 */
void    AppHx711_SetScale(float counts_per_g);
float   AppHx711_GetScale(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_HX711_H */
