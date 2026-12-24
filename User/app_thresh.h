/**
  ******************************************************************************
  * @file    app_thresh.h
  * @brief   阈值与超重判定模块
  ******************************************************************************
  *
  *  阈值统一用"克"保存, 显示时再按单位换算, 这样切换单位不会影响判定。
  *
  ******************************************************************************
  */

#ifndef __APP_THRESH_H
#define __APP_THRESH_H

#include "stm32f10x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void    AppThresh_Init(void);

/* 当前阈值 (克) */
float   AppThresh_GetG(void);

/* 阈值加/减一个步长, 减到 0 为止 */
void    AppThresh_StepUp(void);
void    AppThresh_StepDown(void);

/* 判定: 重量超过阈值返回 1 */
uint8_t AppThresh_IsOver(float weight_g);

#ifdef __cplusplus
}
#endif

#endif /* __APP_THRESH_H */
