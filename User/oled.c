/**
  ******************************************************************************
  * @file    oled.c
  * @brief   0.96 寸 SSD1306 128x64 OLED 驱动 (软件 I2C, 中英文混排)
  ******************************************************************************
  *
  *  1KB 显存, 先画内存再整屏刷新, 不闪烁。
  *  字符按 UTF-8 解析: 0x00~0x7F 走 8x16 ASCII, 三字节汉字走 16x16 汉字表。
  ******************************************************************************
  */

#include "oled.h"
#include "oled_font.h"
#include <string.h>

/* ==========================================================================
 * 显存
 * ========================================================================== */

static uint8_t s_buf[OLED_WIDTH * OLED_HEIGHT / 8];

/* ==========================================================================
 * 软件 I2C (开漏输出)
 * ========================================================================== */

#define SCL_H()     (OLED_SCL_PORT->BSRR = OLED_SCL_PIN)
#define SCL_L()     (OLED_SCL_PORT->BRR  = OLED_SCL_PIN)
#define SDA_H()     (OLED_SDA_PORT->BSRR = OLED_SDA_PIN)
#define SDA_L()     (OLED_SDA_PORT->BRR  = OLED_SDA_PIN)

/* 约 0.8us (72MHz) -> 约 400kHz, 不超 SSD1306 上限 */
static void i2c_delay(void)
{
    volatile uint32_t i = 20U;
    while (i--)
    {
        __NOP();
    }
}

static void i2c_start(void)
{
    SDA_H();
    SCL_H();
    i2c_delay();
    SDA_L();
    i2c_delay();
    SCL_L();
    i2c_delay();
}

static void i2c_stop(void)
{
    SDA_L();
    i2c_delay();
    SCL_H();
    i2c_delay();
    SDA_H();
    i2c_delay();
}

static void i2c_write_byte(uint8_t b)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        if (b & 0x80)
        {
            SDA_H();
        }
        else
        {
            SDA_L();
        }
        b <<= 1;

        i2c_delay();
        SCL_H();
        i2c_delay();
        SCL_L();
        i2c_delay();
    }

    /* 第 9 个时钟, 释放 SDA 等应答 (不检查) */
    SDA_H();
    i2c_delay();
    SCL_H();
    i2c_delay();
    SCL_L();
    i2c_delay();
}

static void oled_write(uint8_t ctrl, const uint8_t *data, uint16_t len)
{
    uint16_t i;

    i2c_start();
    i2c_write_byte(OLED_I2C_ADDR);
    i2c_write_byte(ctrl);
    for (i = 0; i < len; i++)
    {
        i2c_write_byte(data[i]);
    }
    i2c_stop();
}

static void oled_cmd(uint8_t cmd)
{
    oled_write(0x00, &cmd, 1);
}

/* ==========================================================================
 * 初始化
 * ========================================================================== */

void OLED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(OLED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = OLED_SCL_PIN | OLED_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(OLED_SCL_PORT, &GPIO_InitStructure);

    SCL_H();
    SDA_H();

    /* 上电等待模块内部复位, 约 50ms */
    {
        volatile uint32_t d = 300000;
        while (d--) { __NOP(); }
    }

    oled_cmd(0xAE);                    /* 关显示 */
    oled_cmd(0xD5); oled_cmd(0x80);    /* 时钟分频 */
    oled_cmd(0xA8); oled_cmd(0x3F);    /* 1/64 多路复用 */
    oled_cmd(0xD3); oled_cmd(0x00);    /* 显示偏移 */
    oled_cmd(0x40);                    /* 起始行 0 */
    oled_cmd(0x8D); oled_cmd(0x14);    /* 电荷泵开 */
    oled_cmd(0x20); oled_cmd(0x02);    /* 页寻址 */
    oled_cmd(0xA1);                    /* 段重映射 */
    oled_cmd(0xC8);                    /* COM 反向扫描 */
    oled_cmd(0xDA); oled_cmd(0x12);    /* COM 引脚 */
    oled_cmd(0x81); oled_cmd(0xCF);    /* 对比度 */
    oled_cmd(0xD9); oled_cmd(0xF1);    /* 预充电 */
    oled_cmd(0xDB); oled_cmd(0x30);    /* VCOMH */
    oled_cmd(0xA4);                    /* 按显存显示 */
    oled_cmd(0xA6);                    /* 正常显示 */
    oled_cmd(0x2E);                    /* 关滚动 */
    oled_cmd(0xAF);                    /* 开显示 */

    OLED_Clear();
    OLED_Refresh();
}

/* ==========================================================================
 * 显存操作
 * ========================================================================== */

void OLED_Clear(void)
{
    memset(s_buf, 0x00, sizeof(s_buf));
}

void OLED_SetPixel(uint8_t x, uint8_t y, uint8_t on)
{
    uint16_t idx;

    if ((x >= OLED_WIDTH) || (y >= OLED_HEIGHT))
    {
        return;
    }

    idx = (uint16_t)((y >> 3) * OLED_WIDTH + x);
    if (on)
    {
        s_buf[idx] |= (uint8_t)(1U << (y & 7));
    }
    else
    {
        s_buf[idx] &= (uint8_t)~(1U << (y & 7));
    }
}

void OLED_Refresh(void)
{
    uint8_t page;

    for (page = 0; page < 8; page++)
    {
        oled_cmd((uint8_t)(0xB0 | page));
        oled_cmd(0x00);
        oled_cmd(0x10);
        oled_write(0x40, &s_buf[(uint16_t)page * OLED_WIDTH], OLED_WIDTH);
    }
}

const uint8_t *OLED_GetBuffer(void)
{
    return s_buf;
}

void OLED_InvertRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t i, j;

    for (j = 0; j < h; j++)
    {
        for (i = 0; i < w; i++)
        {
            uint8_t px = (uint8_t)(x + i);
            uint8_t py = (uint8_t)(y + j);
            uint16_t idx;
            uint8_t bit;

            if ((px >= OLED_WIDTH) || (py >= OLED_HEIGHT))
            {
                continue;
            }
            idx = (uint16_t)((py >> 3) * OLED_WIDTH + px);
            bit = (uint8_t)(1U << (py & 7));
            s_buf[idx] ^= bit;
        }
    }
}

/* ==========================================================================
 * 文本绘制
 * ========================================================================== */

/* 8x16 ASCII: 前 8 字节 = 上半页 8 列, 后 8 字节 = 下半页 8 列 */
void OLED_ShowChar16(uint8_t x, uint8_t y, char ch)
{
    const uint8_t *p;
    uint8_t col, bit;

    if ((uint8_t)ch < 0x20U)
    {
        return;                         /* 控制字符不画 */
    }

    p = OLED_ASCII8x16[(uint8_t)ch - 0x20U];

    for (col = 0; col < 8; col++)
    {
        uint8_t hi = p[col];
        uint8_t lo = p[col + 8];

        for (bit = 0; bit < 8; bit++)
        {
            if (hi & (1U << bit))
            {
                OLED_SetPixel((uint8_t)(x + col), (uint8_t)(y + bit), 1);
            }
            if (lo & (1U << bit))
            {
                OLED_SetPixel((uint8_t)(x + col), (uint8_t)(y + 8 + bit), 1);
            }
        }
    }
}

/* 16x16 汉字: 前 16 字节 = 上半页, 后 16 字节 = 下半页 */
void OLED_ShowCN(uint8_t x, uint8_t y, const char *utf8)
{
    const uint8_t *d = OLED_FontFindCN(utf8);
    uint8_t col, bit;

    if (d == 0)
    {
        OLED_ShowChar16(x, y, '?');
        return;
    }

    for (col = 0; col < 16; col++)
    {
        uint8_t hi = d[col];
        uint8_t lo = d[col + 16];

        for (bit = 0; bit < 8; bit++)
        {
            if (hi & (1U << bit))
            {
                OLED_SetPixel((uint8_t)(x + col), (uint8_t)(y + bit), 1);
            }
            if (lo & (1U << bit))
            {
                OLED_SetPixel((uint8_t)(x + col), (uint8_t)(y + 8 + bit), 1);
            }
        }
    }
}

void OLED_ShowString16(uint8_t x, uint8_t y, const char *utf8)
{
    const uint8_t *s = (const uint8_t *)utf8;

    if (s == 0)
    {
        return;
    }

    while (*s)
    {
        if (*s < 0x80U)
        {
            OLED_ShowChar16(x, y, (char)(*s));
            x = (uint8_t)(x + OLED_ASCII_W);
            s += 1;
        }
        else
        {
            if (OLED_FontFindCN((const char *)s) != 0)
            {
                OLED_ShowCN(x, y, (const char *)s);
                x = (uint8_t)(x + OLED_CN_W);
            }
            else
            {
                OLED_ShowChar16(x, y, '?');
                x = (uint8_t)(x + OLED_ASCII_W);
            }
            s += 3;                     /* UTF-8 汉字 3 字节 */
        }

        if (x >= OLED_WIDTH)
        {
            break;
        }
    }
}

uint8_t OLED_TextWidth16(const char *utf8)
{
    const uint8_t *s = (const uint8_t *)utf8;
    uint8_t w = 0;

    if (s == 0)
    {
        return 0;
    }

    while (*s)
    {
        if (*s < 0x80U)
        {
            w = (uint8_t)(w + OLED_ASCII_W);
            s += 1;
        }
        else
        {
            w = (uint8_t)(w + OLED_CN_W);
            s += 3;
        }
    }
    return w;
}

/* ==========================================================================
 * 数值格式化
 * ========================================================================== */

void OLED_FormatInt(char *out, uint8_t out_size, int32_t v)
{
    char tmp[12];
    uint8_t n = 0;
    uint8_t i = 0;
    uint32_t uv;

    if ((out == 0) || (out_size < 2U))
    {
        return;
    }

    if (v < 0)
    {
        out[i++] = '-';
        uv = (uint32_t)(-v);
    }
    else
    {
        uv = (uint32_t)v;
    }

    do
    {
        tmp[n++] = (char)('0' + (uv % 10U));
        uv /= 10U;
    } while (uv && n < sizeof(tmp));

    while (n && i < (uint8_t)(out_size - 1U))
    {
        out[i++] = tmp[--n];
    }
    out[i] = '\0';
}

void OLED_FormatFloat(char *out, uint8_t out_size, float v, uint8_t decimals)
{
    int32_t scaled;
    int32_t ip, fp;
    char tmp[12];
    uint8_t n = 0;
    uint8_t i = 0;
    uint8_t k;
    int32_t div = 1;
    uint8_t neg = 0;

    if ((out == 0) || (out_size < 2U))
    {
        return;
    }

    if (v != v)                         /* NaN */
    {
        out[0] = '-';
        out[1] = '\0';
        return;
    }

    if (decimals > 3U)
    {
        decimals = 3U;
    }

    for (k = 0; k < decimals; k++)
    {
        div *= 10;
    }

    if (v >= 0.0f)
    {
        scaled = (int32_t)(v * (float)div + 0.5f);
    }
    else
    {
        scaled = (int32_t)(v * (float)div - 0.5f);
    }

    if (scaled < 0)
    {
        neg = 1;
        scaled = -scaled;
    }

    ip = scaled / div;
    fp = scaled % div;

    if (ip > 99999999L)                 /* 防溢出 */
    {
        ip = 99999999L;
    }

    do
    {
        tmp[n++] = (char)('0' + (ip % 10));
        ip /= 10;
    } while (ip && n < sizeof(tmp));

    if (neg && i < (uint8_t)(out_size - 1U))
    {
        out[i++] = '-';
    }
    while (n && i < (uint8_t)(out_size - 1U))
    {
        out[i++] = tmp[--n];
    }

    if (decimals && (i < (uint8_t)(out_size - 1U)))
    {
        out[i++] = '.';
        while ((div > 1) && (i < (uint8_t)(out_size - 1U)))
        {
            div /= 10;
            out[i++] = (char)('0' + ((fp / div) % 10));
        }
    }

    out[i] = '\0';
}
