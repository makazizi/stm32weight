/**
  ******************************************************************************
  * @file    hx711.c
  * @brief   HX711 24-bit 称重 ADC 驱动 (STM32F10x 标准外设库)
  ******************************************************************************
  *
  *  时序要点 (HX711 数据手册):
  *    1. 转换完成后 DOUT 由高变低。
  *    2. 每个 PD_SCK 上升沿移出一位, 高位在前, 共 24 位。
  *    3. PD_SCK 高电平 0.2us ~ 50us; 24 位后补 1~3 个脉冲决定下次通道/增益。
  *    4. PD_SCK 保持高电平超过 60us 进入掉电模式。
  *
  *  本驱动不依赖定时器与中断, 只用 __NOP 做短延时。
  ******************************************************************************
  */

#include "hx711.h"

/* ==========================================================================
 * 内部状态
 * ========================================================================== */

static int32_t    s_offset = 0;
static float      s_scale  = 1.0f;
static HX711_Gain s_gain   = HX711_GAIN_A128;

/* ==========================================================================
 * 位操作宏
 * ========================================================================== */

#define HX711_SCK_H()   (HX711_SCK_PORT->BSRR = HX711_SCK_PIN)
#define HX711_SCK_L()   (HX711_SCK_PORT->BRR  = HX711_SCK_PIN)
#define HX711_DOUT_GET() \
    (((HX711_DOUT_PORT->IDR & HX711_DOUT_PIN) != 0U) ? 1U : 0U)

/* ==========================================================================
 * 延时
 * ========================================================================== */

static void HX711_DelayUs(uint32_t us)
{
    volatile uint32_t n = us * 24U;

    while (n--)
    {
        __NOP();
    }
}

/* ==========================================================================
 * 初始化
 * ========================================================================== */

void HX711_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(HX711_GPIO_CLK, ENABLE);

    /* SCK: 推挽输出, 初始低 (高电平会把芯片拉进掉电模式) */
    GPIO_InitStructure.GPIO_Pin   = HX711_SCK_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(HX711_SCK_PORT, &GPIO_InitStructure);
    HX711_SCK_L();

    /* DOUT: 上拉输入, 模块没接时读到高电平 */
    GPIO_InitStructure.GPIO_Pin   = HX711_DOUT_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(HX711_DOUT_PORT, &GPIO_InitStructure);

    s_gain = HX711_GAIN_A128;
}

/* ==========================================================================
 * 状态
 * ========================================================================== */

uint8_t HX711_IsReady(void)
{
    return (HX711_DOUT_GET() == 0U) ? 1U : 0U;
}

/* ==========================================================================
 * 核心: 在 DOUT 已经为低的前提下, 移出 24 位并补脉冲
 * ========================================================================== */

static void hx711_shift_out(int32_t *raw)
{
    uint32_t data = 0;
    uint8_t  i;
    uint8_t  extra;

    for (i = 0U; i < 24U; i++)
    {
        HX711_SCK_H();
        HX711_DelayUs(1U);

        data <<= 1;
        if (HX711_DOUT_GET() != 0U)
        {
            data |= 1U;
        }

        HX711_SCK_L();
        HX711_DelayUs(1U);
    }

    /* 补脉冲: A128 -> 25 个, B32 -> 26 个, A64 -> 27 个 */
    switch (s_gain)
    {
        case HX711_GAIN_B32:  extra = 2U; break;
        case HX711_GAIN_A64:  extra = 3U; break;
        case HX711_GAIN_A128:
        default:              extra = 1U; break;
    }

    for (i = 0U; i < extra; i++)
    {
        HX711_SCK_H();
        HX711_DelayUs(1U);
        HX711_SCK_L();
        HX711_DelayUs(1U);
    }

    /* 24 位补码符号扩展 */
    if ((data & 0x00800000UL) != 0U)
    {
        data |= 0xFF000000UL;
    }

    *raw = (int32_t)data;
}

/* ==========================================================================
 * 非阻塞读
 * ========================================================================== */

HX711_Status HX711_TryRead(int32_t *raw)
{
    if (raw == 0)
    {
        return HX711_ERR_PARAM;
    }

    /* 没准备好就直接返回, 绝不在这里等待 */
    if (HX711_DOUT_GET() != 0U)
    {
        return HX711_BUSY;
    }

    hx711_shift_out(raw);
    return HX711_OK;
}

/* ==========================================================================
 * 阻塞读 (带超时)
 * ========================================================================== */

HX711_Status HX711_Read(int32_t *raw)
{
    uint32_t guard = 0;

    if (raw == 0)
    {
        return HX711_ERR_PARAM;
    }

    while (HX711_DOUT_GET() != 0U)
    {
        if (++guard > HX711_READY_TIMEOUT)
        {
            return HX711_ERR_TIMEOUT;
        }
    }

    hx711_shift_out(raw);
    return HX711_OK;
}

/* ==========================================================================
 * 多次平均
 * ========================================================================== */

HX711_Status HX711_ReadAverage(uint8_t times, int32_t *raw)
{
    int64_t      sum    = 0;
    int32_t      value  = 0;
    uint8_t      i;
    uint8_t      ok_cnt = 0U;
    HX711_Status st;

    if (raw == 0)
    {
        return HX711_ERR_PARAM;
    }

    if (times == 0U)
    {
        times = 1U;
    }

    for (i = 0U; i < times; i++)
    {
        st = HX711_Read(&value);
        if (st != HX711_OK)
        {
            return st;
        }
        sum += value;
        ok_cnt++;
    }

    if (ok_cnt == 0U)
    {
        return HX711_ERR_TIMEOUT;
    }

    *raw = (int32_t)(sum / (int32_t)ok_cnt);
    return HX711_OK;
}

/* ==========================================================================
 * 增益 / 电源
 * ========================================================================== */

void HX711_SetGain(HX711_Gain gain)
{
    s_gain = gain;
}

HX711_Gain HX711_GetGain(void)
{
    return s_gain;
}

void HX711_PowerDown(void)
{
    HX711_SCK_H();
    HX711_DelayUs(100U);          /* >60us 进入掉电 */
}

void HX711_PowerUp(void)
{
    HX711_SCK_L();
    HX711_DelayUs(1000U);
}

/* ==========================================================================
 * 去皮 / 标定
 * ========================================================================== */

HX711_Status HX711_Tare(uint8_t times)
{
    int32_t raw;
    HX711_Status st;

    st = HX711_ReadAverage(times, &raw);
    if (st != HX711_OK)
    {
        return st;
    }

    s_offset = raw;
    return HX711_OK;
}

HX711_Status HX711_Calibrate(float known_weight, uint8_t times)
{
    int32_t raw;
    HX711_Status st;
    float delta;

    if ((known_weight == 0.0f) || (known_weight != known_weight))
    {
        return HX711_ERR_PARAM;
    }

    st = HX711_ReadAverage(times, &raw);
    if (st != HX711_OK)
    {
        return st;
    }

    delta = (float)(raw - s_offset);
    if (delta == 0.0f)
    {
        return HX711_ERR_PARAM;
    }

    s_scale = delta / known_weight;
    return HX711_OK;
}

/* ==========================================================================
 * 换算
 * ========================================================================== */

void HX711_SetOffset(int32_t offset)
{
    s_offset = offset;
}

int32_t HX711_GetOffset(void)
{
    return s_offset;
}

void HX711_SetScale(float counts_per_unit)
{
    s_scale = counts_per_unit;
}

float HX711_GetScale(void)
{
    return s_scale;
}

float HX711_RawToWeight(int32_t raw)
{
    if (s_scale == 0.0f)
    {
        return 0.0f;
    }

    return (float)(raw - s_offset) / s_scale;
}

HX711_Status HX711_GetWeight(uint8_t times, float *weight)
{
    int32_t raw;
    HX711_Status st;

    if (weight == 0)
    {
        return HX711_ERR_PARAM;
    }

    st = HX711_ReadAverage(times, &raw);
    if (st != HX711_OK)
    {
        return st;
    }

    *weight = HX711_RawToWeight(raw);
    return HX711_OK;
}

/* ==========================================================================
 * 在线检测
 * ========================================================================== */

uint8_t HX711_IsOnline(void)
{
    uint32_t guard = 0;

    while (HX711_DOUT_GET() != 0U)
    {
        if (++guard > HX711_READY_TIMEOUT)
        {
            return 0U;
        }
    }
    return 1U;
}
