/**
  ******************************************************************************
  * @file    key.h
  * @brief   4 路独立按键驱动 (带消抖、长按、长按连发)
  ******************************************************************************
  *
  *  硬件 (本板 button1~button4): 一端接 MCU 引脚, 另一端接 GND
  *      K1 -> PB12
  *      K2 -> PB13
  *      K3 -> PB14
  *      K4 -> PB15
  *  按下为低电平, 引脚使用内部上拉。
  *
  *  事件时序 (以 K4 为例):
  *      按下 ---> DOWN
  *      按住 1.5s ---> LONG
  *      之后每 1s ---> REPEAT (可持续)
  *      松手 ---> 若没触发过 LONG/REPEAT 则发 UP (短按)
  ******************************************************************************
  */

#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KEY_COUNT           4

#define KEY_K1              0       /* PB12 */
#define KEY_K2              1       /* PB13 */
#define KEY_K3              2       /* PB14 */
#define KEY_K4              3       /* PB15 */

#define KEY_LONG_MS         1500    /* 长按判定 */
#define KEY_REPEAT_MS       1000    /* 长按之后的连发间隔 */

typedef enum
{
    KEY_EVT_NONE = 0,
    KEY_EVT_DOWN,           /* 刚按下                 */
    KEY_EVT_UP,             /* 松开 (短按)             */
    KEY_EVT_LONG,           /* 按住超过 KEY_LONG_MS    */
    KEY_EVT_REPEAT          /* 长按后每 KEY_REPEAT_MS 一次 */
} KEY_Event;

void        KEY_Init(void);
void        KEY_Scan(void);                     /* 固定 10ms 调用一次 */
KEY_Event   KEY_GetEvent(uint8_t idx);          /* 读取并清除事件 */
uint8_t     KEY_IsDown(uint8_t idx);

#ifdef __cplusplus
}
#endif

#endif /* __KEY_H */
