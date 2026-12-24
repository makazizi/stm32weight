/**
  ******************************************************************************
  * @file    app_hx711.c
  * @brief   称重模块实现: 采样 + 三级滤波 + 零点/去皮/单位
  ******************************************************************************
  *
  *  数字为什么不会抖 (三级处理)
  *    1. 20ms 轮询 HX711, 保证 10Hz 每一帧都能抓到, 不丢帧
  *    2. 16 点滑动窗口, 排序后丢掉两端各 3 个极值再平均 (抗毛刺)
  *       突变超过 FILTER_RESET_COUNTS 立刻重置窗口, 保证加载响应不拖沓
  *    3. 稳定 1.5 秒后把平均值冻结成显示值, 直到变化超过解锁门限
  ******************************************************************************
  */

#include "app_hx711.h"
#include "hx711.h"

/* ==========================================================================
 * 参数
 * ========================================================================== */

#define SAMPLE_PERIOD_MS        20U     /* 轮询周期, 对应 HX711 10Hz     */
#define SETTLE_MS               500U    /* 上电稳定时间                   */
#define OFFLINE_TIMEOUT_MS      1500U   /* 超时判定掉线                   */

#define AVG_WIN                 16U     /* 滤波窗口点数                   */
#define TRIM_N                  3U      /* 两端各丢弃的极值个数           */
#define FILTER_RESET_COUNTS     4000L   /* 突变重置门限                   */

#define DEADBAND_G              0.20f   /* 显示死区 (克模式)              */
#define DEADBAND_KG_G           2.0f    /* 显示死区 (千克模式)            */

#define LOCK_BAND_G             0.60f   /* 稳定判定带宽                   */
#define LOCK_BAND_KG_G          6.0f
#define LOCK_SAMPLES            15U     /* 15 次 = 1.5 秒                 */
#define UNLOCK_BAND_G           1.00f   /* 超过该变化才解锁               */
#define UNLOCK_BAND_KG_G        10.0f

#define DEFAULT_COUNTS_PER_G    430.0f  /* 未标定时的兜底系数             */

/* ==========================================================================
 * 内部状态
 * ========================================================================== */

static int32_t  s_buf[AVG_WIN];
static uint8_t  s_buf_cnt;
static uint8_t  s_buf_idx;
static int32_t  s_raw_avg;

static int32_t  s_offset;       /* 校准零点 (原始值)  */
static float    s_tare_g;       /* 去皮量 (克)        */
static float    s_scale;        /* counts / g         */
static float    s_weight_g;     /* 显示重量 (克)      */

static uint8_t  s_locked;       /* 显示已锁定         */
static uint8_t  s_stable_cnt;
static float    s_lock_ref;
static float    s_lock_sum;

static uint8_t  s_unit_kg;
static uint8_t  s_online;

static uint32_t s_last_sample_ms;
static uint32_t s_last_ok_ms;
static uint8_t  s_settled;

/* ==========================================================================
 * 内部工具
 * ========================================================================== */

static float app_absf(float v)
{
    return (v < 0.0f) ? -v : v;
}

static int32_t app_abs32(int32_t v)
{
    return (v < 0) ? -v : v;
}

/* 滑动窗口 + 去极值平均: 排序后丢掉两端各 TRIM_N 个, 剩下的求平均 */
static int32_t filter_raw(void)
{
    int32_t  tmp[AVG_WIN];
    int32_t  sum = 0;
    uint8_t  n = s_buf_cnt;
    uint8_t  i, j, lo, hi, used;

    if (n == 0U)
    {
        return s_raw_avg;
    }

    for (i = 0; i < n; i++)
    {
        tmp[i] = s_buf[i];
    }

    for (i = 1U; i < n; i++)            /* 插入排序, n <= 16 */
    {
        int32_t v = tmp[i];
        j = i;
        while ((j > 0U) && (tmp[j - 1U] > v))
        {
            tmp[j] = tmp[j - 1U];
            j--;
        }
        tmp[j] = v;
    }

    if (n >= (2U * TRIM_N + 1U))
    {
        lo = TRIM_N;
        hi = (uint8_t)(n - TRIM_N);
    }
    else
    {
        lo = 0U;
        hi = n;
    }

    for (i = lo; i < hi; i++)
    {
        sum += tmp[i];
    }

    used = (uint8_t)(hi - lo);
    if (used == 0U)
    {
        return s_raw_avg;
    }

    return sum / (int32_t)used;
}

/* 原始值 -> 克 (减去零点) */
static float raw_to_g(int32_t raw)
{
    if (s_scale == 0.0f)
    {
        return 0.0f;
    }
    return (float)(raw - s_offset) / s_scale;
}

/* 显示更新: 死区 + 稳定锁定 */
static void update_display(float w)
{
    float db       = s_unit_kg ? DEADBAND_KG_G : DEADBAND_G;
    float lock_b   = s_unit_kg ? LOCK_BAND_KG_G : LOCK_BAND_G;
    float unlock_b = s_unit_kg ? UNLOCK_BAND_KG_G : UNLOCK_BAND_G;

    if (!s_locked)
    {
        if (app_absf(w - s_lock_ref) <= lock_b)
        {
            if (s_stable_cnt < 255U)
            {
                s_stable_cnt++;
                s_lock_sum += w;
            }
        }
        else
        {
            s_lock_ref   = w;
            s_stable_cnt = 1U;          /* 本次采样已计入 sum */
            s_lock_sum   = w;
        }

        if ((s_buf_cnt < 4U) || (app_absf(w - s_weight_g) > db))
        {
            s_weight_g = w;
        }

        /* 够稳了: 用稳定期平均值冻结, 比取最后一次采样准 */
        if (s_stable_cnt >= LOCK_SAMPLES)
        {
            s_locked   = 1U;
            s_weight_g = s_lock_sum / (float)s_stable_cnt;
        }
    }
    else
    {
        if (app_absf(w - s_weight_g) > unlock_b)
        {
            s_locked     = 0U;
            s_stable_cnt = 1U;
            s_lock_ref   = w;
            s_lock_sum   = w;
            s_weight_g   = w;
        }
    }
}

/* 去皮 / 校准后重新开始稳定判定 */
static void reset_display(void)
{
    s_locked     = 0U;
    s_stable_cnt = 0U;
    s_lock_ref   = 0.0f;
    s_lock_sum   = 0.0f;
    s_weight_g   = 0.0f;
}

/* ==========================================================================
 * 采样
 * ========================================================================== */

static uint8_t sample_once(void)
{
    int32_t raw;

    if (HX711_TryRead(&raw) == HX711_OK)
    {
        /* 突变: 重开窗口, 避免 1.6 秒平均把响应拖慢 */
        if ((s_buf_cnt >= 4U) &&
            (app_abs32(raw - s_raw_avg) > FILTER_RESET_COUNTS))
        {
            s_buf_cnt = 0U;
            s_buf_idx = 0U;
        }

        s_buf[s_buf_idx] = raw;
        s_buf_idx = (uint8_t)((s_buf_idx + 1U) % AVG_WIN);
        if (s_buf_cnt < AVG_WIN)
        {
            s_buf_cnt++;
        }

        s_raw_avg = filter_raw();

        update_display(raw_to_g(s_raw_avg) - s_tare_g);
        return 1U;
    }

    return 0U;
}

/* ==========================================================================
 * 对外接口
 * ========================================================================== */

void AppHx711_Init(void)
{
    uint8_t i;

    for (i = 0; i < AVG_WIN; i++)
    {
        s_buf[i] = 0;
    }

    s_buf_cnt     = 0U;
    s_buf_idx     = 0U;
    s_raw_avg     = 0;
    s_offset      = 0;
    s_tare_g      = 0.0f;
    s_scale       = DEFAULT_COUNTS_PER_G;
    s_weight_g    = 0.0f;
    s_locked      = 0U;
    s_stable_cnt  = 0U;
    s_lock_ref    = 0.0f;
    s_lock_sum    = 0.0f;
    s_unit_kg     = 0U;
    s_online      = 1U;
    s_last_sample_ms = 0U;
    s_last_ok_ms     = 0U;
    s_settled        = 0U;

    HX711_Init();
}

void AppHx711_Task(uint32_t now_ms)
{
    /* 上电先等模块稳定 */
    if (!s_settled)
    {
        if (now_ms >= SETTLE_MS)
        {
            s_settled        = 1U;
            s_last_sample_ms = now_ms;
            s_last_ok_ms     = now_ms;
        }
        return;
    }

    if ((now_ms - s_last_sample_ms) >= SAMPLE_PERIOD_MS)
    {
        s_last_sample_ms = now_ms;

        if (sample_once())
        {
            s_last_ok_ms = now_ms;
            s_online     = 1U;
        }
        else if ((now_ms - s_last_ok_ms) > OFFLINE_TIMEOUT_MS)
        {
            s_online = 0U;
        }
    }
}

float AppHx711_GetWeightG(void)
{
    return s_weight_g;
}

float AppHx711_GetWeightInUnit(void)
{
    return s_unit_kg ? (s_weight_g / 1000.0f) : s_weight_g;
}

int32_t AppHx711_GetRaw(void)
{
    return s_raw_avg;
}

uint8_t AppHx711_IsOnline(void)
{
    return s_online;
}

uint8_t AppHx711_IsStable(void)
{
    return s_locked;
}

void AppHx711_CalibrateZero(void)
{
    if (s_buf_cnt > 0U)
    {
        s_offset = s_raw_avg;
        s_tare_g = 0.0f;
        reset_display();
    }
}

void AppHx711_Tare(void)
{
    if (s_buf_cnt > 0U)
    {
        s_tare_g = raw_to_g(s_raw_avg);
        reset_display();
    }
}

void AppHx711_ToggleUnit(void)
{
    s_unit_kg = s_unit_kg ? 0U : 1U;
    reset_display();
}

uint8_t AppHx711_IsUnitKg(void)
{
    return s_unit_kg;
}

void AppHx711_SetScale(float counts_per_g)
{
    if (counts_per_g != 0.0f)
    {
        s_scale = counts_per_g;
        reset_display();
    }
}

float AppHx711_GetScale(void)
{
    return s_scale;
}
