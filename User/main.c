/**
  ******************************************************************************
  * @file    main.c
  * @brief   STM32F103C8T6 电子秤主程序
  ******************************************************************************
  *
  *  原理图对应 (本板)
  *      H2  HX711 : 1=VCC  2=PB11(SCK)  3=PB10(DT)  4=GND
  *      H1  OLED  : 1=VCC  2=GND        3=PB8(SCL)  4=PB9(SDA)
  *      K1~K4     : PB12 / PB13 / PB14 / PB15, 按下接地
  *
  *  程序分层
  *      驱动层 : hx711.c / oled.c / oled_font.c / key.c
  *      模块层 : app_hx711.c  称重 (采样/滤波/零点/去皮/单位)
  *               app_thresh.c 阈值与超重判定
  *               app_key.c    按键扫描与功能分发
  *               app_oled.c   界面绘制
  *      调度层 : app.c       1ms 时基 + 时间片
  *      入口   : main.c      把上面这些装起来
  *
  *  按键
  *      K1 单击 : 校准 (空秤, 以当前值为 0 点)
  *      K2 单击 : 单位 克 / 千克
  *      K3 单击 : 去皮
  *      K4 单击 : 阈值 +50 克
  *      K4 长按 : 阈值 -50 克, 按住不放每秒再减 50
  ******************************************************************************
  */

#include "stm32f10x.h"

#include "app.h"            /* 调度 */
#include "app_hx711.h"      /* 称重模块 */
#include "app_thresh.h"     /* 阈值模块 */
#include "app_key.h"        /* 按键模块 */
#include "app_oled.h"       /* 显示模块 */

int main(void)
{
    /* 1ms 时基, 供各模块排版任务用 */
    SysTick_Config(SystemCoreClock / 1000U);

    /* ---- 各模块初始化 (顺序有依赖: 显示要用到称重数据, 所以称重先初始化) ---- */
    AppHx711_Init();        /* HX711 引脚 + 滤波状态 */
    AppThresh_Init();       /* 默认阈值 */
    AppKey_Init();          /* 按键引脚 */
    AppOled_Init();         /* OLED + 首屏 */

    /* ---- 进入调度, 不返回 ---- */
    App_Run();

    return 0;
}
