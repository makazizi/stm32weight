/**
  ******************************************************************************
  * @file    hx711.h
  * @brief   HX711 24-bit 称重 ADC 驱动 (STM32F10x 标准外设库)
  * @note    提供阻塞与非阻塞两种读取方式; 非阻塞用于主循环轮询, 不会卡住程序。
  ******************************************************************************
  *
  *  硬件连接 (本板 H2 端子, 网络名 PB11 / PB10)
  *
  *      H2-1  +3.3V
  *      H2-2  PB11  ---->  模块 SCK (PD_SCK)  MCU 输出
  *      H2-3  PB10  <----  模块 DT  (DOUT)    MCU 输入
  *      H2-4  GND
  *
  *  若模块丝印顺序相反, 把 HX711_PIN_SWAPPED 改成 1 即可。
  *  ！DOUT 必须配成输入, 否则会与模块输出对顶。
  *
  ******************************************************************************
  */

#ifndef __HX711_H
#define __HX711_H

#include "stm32f10x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ==========================================================================
 * 引脚映射
 * ========================================================================== */

/* H2 端子从左到右: VCC | SCK | DT | GND
 *   H2-1 = +3.3V
 *   H2-2 = PB11  -> SCK  (MCU 输出)
 *   H2-3 = PB10  <- DT   (MCU 输入, DOUT)
 *   H2-4 = GND
 * 若你的模块顺序是 VCC|DT|SCK|GND, 把下面两行 pin 对调即可。
 */
#define HX711_SCK_PORT          GPIOB
#define HX711_SCK_PIN           GPIO_Pin_11      /* H2-2  SCK */

#define HX711_DOUT_PORT         GPIOB
#define HX711_DOUT_PIN          GPIO_Pin_10      /* H2-3  DT  */

#define HX711_GPIO_CLK          RCC_APB2Periph_GPIOB

/* 阻塞读时的超时循环次数 (约 100ms 量级), 仅用于初始化和自检 */
#define HX711_READY_TIMEOUT     2000000UL

/* 上电稳定时间 (ms), 由上层延时 */
#define HX711_POWERUP_MS        500

/* ==========================================================================
 * 类型
 * ========================================================================== */

typedef enum
{
    HX711_OK          = 0,      /* 读取成功                     */
    HX711_ERR_TIMEOUT = 1,      /* 等不到 DOUT 低: 模块未接/未上电 */
    HX711_ERR_PARAM   = 2,      /* 参数错误                     */
    HX711_BUSY        = 3       /* 非阻塞读: 数据还没准备好      */
} HX711_Status;

typedef enum
{
    HX711_GAIN_A128 = 1,
    HX711_GAIN_B32  = 2,
    HX711_GAIN_A64  = 3
} HX711_Gain;

/* ==========================================================================
 * API
 * ========================================================================== */

void            HX711_Init(void);
uint8_t         HX711_IsReady(void);

/* 非阻塞读: DOUT 未就绪时立即返回 HX711_BUSY, 不等待。
 * 主循环里用这个, 配合 HX711_IsReady() 判断即可。            */
HX711_Status    HX711_TryRead(int32_t *raw);

/* 阻塞读: 等待就绪, 带超时。仅初始化/自检时使用。            */
HX711_Status    HX711_Read(int32_t *raw);

/* 连读 times 次取平均 (会阻塞) */
HX711_Status    HX711_ReadAverage(uint8_t times, int32_t *raw);

void            HX711_SetGain(HX711_Gain gain);
HX711_Gain      HX711_GetGain(void);

void            HX711_PowerDown(void);
void            HX711_PowerUp(void);

HX711_Status    HX711_Tare(uint8_t times);
HX711_Status    HX711_Calibrate(float known_weight, uint8_t times);

void            HX711_SetOffset(int32_t offset);
int32_t         HX711_GetOffset(void);
void            HX711_SetScale(float counts_per_unit);
float           HX711_GetScale(void);

float           HX711_RawToWeight(int32_t raw);
HX711_Status    HX711_GetWeight(uint8_t times, float *weight);

uint8_t         HX711_IsOnline(void);

#ifdef __cplusplus
}
#endif

#endif /* __HX711_H */
