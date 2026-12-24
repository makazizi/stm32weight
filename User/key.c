/**
  ******************************************************************************
  * @file    key.c
  * @brief   4 路按键驱动: 10ms 扫描 + 消抖 + 长按 + 长按连发
  ******************************************************************************
  */

#include "key.h"

/* -------------------------------------------------------------------------- */
/* 引脚定义 (换脚只改这张表)                                                  */
/* -------------------------------------------------------------------------- */

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pin;
} KEY_PinTypeDef;

static const KEY_PinTypeDef s_key_pin[KEY_COUNT] =
{
    { GPIOB, GPIO_Pin_12 },     /* K1 */
    { GPIOB, GPIO_Pin_13 },     /* K2 */
    { GPIOB, GPIO_Pin_14 },     /* K3 */
    { GPIOB, GPIO_Pin_15 }      /* K4 */
};

/* -------------------------------------------------------------------------- */
/* 状态                                                                       */
/* -------------------------------------------------------------------------- */

#define KEY_DEBOUNCE_CNT    2                       /* 2 x 10ms = 20ms 消抖 */
#define KEY_LONG_CNT        (KEY_LONG_MS / 10)      /* 150  */
#define KEY_REPEAT_CNT      (KEY_REPEAT_MS / 10)    /* 100  */

typedef struct
{
    uint8_t   stable;       /* 消抖后的状态: 1 = 按下            */
    uint8_t   raw_last;     /* 上一次采样                        */
    uint8_t   db_cnt;       /* 消抖计数                          */
    uint16_t  hold_cnt;     /* 按住时长 (单位 10ms)              */
    uint8_t   long_fired;   /* 长按已触发                        */
    KEY_Event event;        /* 待取事件                          */
} KEY_StateTypeDef;

static KEY_StateTypeDef s_key[KEY_COUNT];

/* -------------------------------------------------------------------------- */
/* 初始化                                                                     */
/* -------------------------------------------------------------------------- */

void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    uint8_t i;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_12 | GPIO_Pin_13 |
                                    GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;      /* 上拉输入, 按下为低 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    for (i = 0; i < KEY_COUNT; i++)
    {
        s_key[i].stable     = 0;
        s_key[i].raw_last   = 0;
        s_key[i].db_cnt     = 0;
        s_key[i].hold_cnt   = 0;
        s_key[i].long_fired = 0;
        s_key[i].event      = KEY_EVT_NONE;
    }
}

/* -------------------------------------------------------------------------- */
/* 扫描 (每 10ms 一次)                                                        */
/* -------------------------------------------------------------------------- */

void KEY_Scan(void)
{
    uint8_t i;

    for (i = 0; i < KEY_COUNT; i++)
    {
        uint8_t now = (GPIO_ReadInputDataBit(s_key_pin[i].port,
                                             s_key_pin[i].pin) == Bit_RESET) ? 1U : 0U;

        /* ---- 消抖 ---- */
        if (now == s_key[i].raw_last)
        {
            if (s_key[i].db_cnt < 255)
            {
                s_key[i].db_cnt++;
            }
        }
        else
        {
            s_key[i].raw_last = now;
            s_key[i].db_cnt   = 0;
        }

        if (s_key[i].db_cnt >= KEY_DEBOUNCE_CNT)
        {
            if (now != s_key[i].stable)
            {
                s_key[i].stable = now;

                if (now)
                {
                    s_key[i].hold_cnt   = 0;
                    s_key[i].long_fired = 0;
                    s_key[i].event      = KEY_EVT_DOWN;
                }
                else
                {
                    /* 没触发过长按才算短按 */
                    if (!s_key[i].long_fired)
                    {
                        s_key[i].event = KEY_EVT_UP;
                    }
                    s_key[i].hold_cnt = 0;
                }
            }
        }

        /* ---- 按住计时: 长按 + 连发 ---- */
        if (s_key[i].stable)
        {
            if (s_key[i].hold_cnt < 0xFFFF)
            {
                s_key[i].hold_cnt++;
            }

            if (!s_key[i].long_fired)
            {
                if (s_key[i].hold_cnt >= KEY_LONG_CNT)
                {
                    s_key[i].long_fired = 1;
                    s_key[i].event      = KEY_EVT_LONG;
                }
            }
            else if ((s_key[i].hold_cnt > KEY_LONG_CNT) &&
                     (((s_key[i].hold_cnt - KEY_LONG_CNT) % KEY_REPEAT_CNT) == 0U))
            {
                /* 长按之后, 每 KEY_REPEAT_MS 再发一次 */
                s_key[i].event = KEY_EVT_REPEAT;
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/* 取事件                                                                     */
/* -------------------------------------------------------------------------- */

KEY_Event KEY_GetEvent(uint8_t idx)
{
    KEY_Event e;

    if (idx >= KEY_COUNT)
    {
        return KEY_EVT_NONE;
    }

    e = s_key[idx].event;
    s_key[idx].event = KEY_EVT_NONE;
    return e;
}

uint8_t KEY_IsDown(uint8_t idx)
{
    if (idx >= KEY_COUNT)
    {
        return 0;
    }
    return s_key[idx].stable;
}
