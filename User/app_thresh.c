/**
  ******************************************************************************
  * @file    app_thresh.c
  * @brief   阈值模块实现
  ******************************************************************************
  */

#include "app_thresh.h"

/* 每次调节的步长 (克) */
#define THRESHOLD_STEP_G        50.0f

/* 上电默认阈值 (克) */
#define THRESHOLD_DEFAULT_G     1000.0f

static float s_threshold_g;

void AppThresh_Init(void)
{
    s_threshold_g = THRESHOLD_DEFAULT_G;
}

float AppThresh_GetG(void)
{
    return s_threshold_g;
}

void AppThresh_StepUp(void)
{
    s_threshold_g += THRESHOLD_STEP_G;
}

void AppThresh_StepDown(void)
{
    s_threshold_g -= THRESHOLD_STEP_G;
    if (s_threshold_g < 0.0f)
    {
        s_threshold_g = 0.0f;
    }
}

uint8_t AppThresh_IsOver(float weight_g)
{
    return (weight_g > s_threshold_g) ? 1U : 0U;
}
