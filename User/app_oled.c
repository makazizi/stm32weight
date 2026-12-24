/**
  ******************************************************************************
  * @file    app_oled.c
  * @brief   显示模块实现
  ******************************************************************************
  */

#include "app_oled.h"
#include "oled.h"
#include "app_hx711.h"
#include "app_thresh.h"

/* ==========================================================================
 * 界面文字
 *
 * armcc (AC5) 按 GBK 解析源文件, 汉字直接写进字符串字面量会导致引号失配,
 * 报 "missing closing quote"。所以统一用 UTF-8 字节转义,
 * 保证编译出来的字节和 oled_font.c 里的索引一致。
 * 注释里的汉字不影响编译。
 * ========================================================================== */
#define TXT_ZHONGLIANG     "\xE9\x87\x8D\xE9\x87\x8F"                  /* 重量   */
#define TXT_QIANKE         "\xE5\x8D\x83\xE5\x85\x8B"                  /* 千克   */
#define TXT_KE             "\xE5\x85\x8B"                              /* 克     */
#define TXT_CHAOZHONG      "\xE8\xB6\x85\xE9\x87\x8D"                  /* 超重   */
#define TXT_BUCHAOZHONG    "\xE4\xB8\x8D\xE8\xB6\x85\xE9\x87\x8D"      /* 不超重 */

#define DRAW_PERIOD_MS     150U

static uint32_t s_last_ms;

/* ==========================================================================
 * 绘制
 * ========================================================================== */

static void draw(void)
{
    char num[14];
    uint8_t is_kg = AppHx711_IsUnitKg();

    OLED_Clear();

    /* ---------- 第 1 行: 重量 + 单位 ---------- */
    OLED_ShowString16(0, 0, TXT_ZHONGLIANG);
    if (is_kg)
    {
        OLED_ShowString16(80, 0, TXT_QIANKE);
    }
    else
    {
        OLED_ShowString16(96, 0, TXT_KE);
    }

    /* ---------- 第 2 行: 当前重量 ---------- */
    if (!AppHx711_IsOnline())
    {
        OLED_ShowString16(0, 16, "----");
    }
    else if (is_kg)
    {
        OLED_FormatFloat(num, sizeof(num), AppHx711_GetWeightInUnit(), 3U);
        OLED_ShowString16(0, 16, num);
    }
    else
    {
        OLED_FormatFloat(num, sizeof(num), AppHx711_GetWeightInUnit(), 1U);
        OLED_ShowString16(0, 16, num);
    }

    /* ---------- 第 3 行: 超重判定 ---------- */
    if (!AppHx711_IsOnline())
    {
        OLED_ShowString16(0, 32, "NO HX711");
    }
    else if (AppThresh_IsOver(AppHx711_GetWeightG()))
    {
        OLED_ShowString16(0, 32, TXT_CHAOZHONG);
        OLED_InvertRect(0, 32, 34, 16);         /* 反白强调 */
    }
    else
    {
        OLED_ShowString16(0, 32, TXT_BUCHAOZHONG);
    }

    /* ---------- 第 4 行: 阈值 ---------- */
    OLED_ShowString16(0, 48, "TH");
    if (is_kg)
    {
        OLED_FormatFloat(num, sizeof(num),
                         AppThresh_GetG() / 1000.0f, 3U);
    }
    else
    {
        OLED_FormatFloat(num, sizeof(num), AppThresh_GetG(), 1U);
    }
    OLED_ShowString16(24, 48, num);

    OLED_Refresh();
}

/* ==========================================================================
 * 对外接口
 * ========================================================================== */

void AppOled_Init(void)
{
    OLED_Init();
    s_last_ms = 0U;
    draw();                                     /* 首屏 */
}

void AppOled_Task(uint32_t now_ms)
{
    if ((now_ms - s_last_ms) < DRAW_PERIOD_MS)
    {
        return;
    }
    s_last_ms = now_ms;

    draw();
}
