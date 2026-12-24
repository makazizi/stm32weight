/**
  ******************************************************************************
  * @file    app.c
  * @brief   调度层实现: 1ms 时基 + 时间片循环
  ******************************************************************************
  *
  *  没有 while 死等: 每个 Task 都是"到点就干活, 干完立刻返回",
  *  循环末尾 __WFI() 让 CPU 休眠, 由 SysTick 唤醒。
  ******************************************************************************
  */

#include "app.h"
#include "app_hx711.h"
#include "app_key.h"
#include "app_oled.h"

static volatile uint32_t s_tick_ms;

void App_Tick(void)
{
    s_tick_ms++;
}

uint32_t App_Millis(void)
{
    return s_tick_ms;
}

void App_Run(void)
{
    uint32_t now;

    for (;;)
    {
        now = s_tick_ms;

        AppHx711_Task(now);     /* 称重: 20ms 采样一次 */
        AppKey_Task(now);       /* 按键: 10ms 扫描一次 */
        AppOled_Task(now);      /* 显示: 150ms 刷新一次 */

        __WFI();
    }
}
