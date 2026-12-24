/**
  ******************************************************************************
  * @file    app_key.c
  * @brief   按键应用模块实现: 10ms 扫描 + 功能分发
  ******************************************************************************
  */

#include "app_key.h"
#include "key.h"
#include "app_hx711.h"
#include "app_thresh.h"

#define KEY_PERIOD_MS   10U

static uint32_t s_last_ms;

void AppKey_Init(void)
{
    KEY_Init();
    s_last_ms = 0U;
}

void AppKey_Task(uint32_t now_ms)
{
    KEY_Event e;

    if ((now_ms - s_last_ms) < KEY_PERIOD_MS)
    {
        return;
    }
    s_last_ms = now_ms;

    KEY_Scan();

    /* ---- K1: 校准 ---- */
    e = KEY_GetEvent(KEY_K1);
    if (e == KEY_EVT_UP)
    {
        AppHx711_CalibrateZero();
    }

    /* ---- K2: 单位 ---- */
    e = KEY_GetEvent(KEY_K2);
    if (e == KEY_EVT_UP)
    {
        AppHx711_ToggleUnit();
    }

    /* ---- K3: 去皮 ---- */
    e = KEY_GetEvent(KEY_K3);
    if (e == KEY_EVT_UP)
    {
        AppHx711_Tare();
    }

    /* ---- K4: 阈值  单击+ / 长按- / 长按不放每秒再- ---- */
    e = KEY_GetEvent(KEY_K4);
    if (e == KEY_EVT_UP)
    {
        AppThresh_StepUp();
    }
    else if ((e == KEY_EVT_LONG) || (e == KEY_EVT_REPEAT))
    {
        AppThresh_StepDown();
    }
}
