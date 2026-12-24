/**
  ******************************************************************************
  * @file    stm32f10x_it.c
  * @brief   Interrupt service routines.
  ******************************************************************************
  */

#include "stm32f10x_it.h"
#include "app.h"

void NMI_Handler(void) {}
void HardFault_Handler(void) { while (1) {} }
void MemManage_Handler(void) { while (1) {} }
void BusFault_Handler(void) { while (1) {} }
void UsageFault_Handler(void) { while (1) {} }
void SVC_Handler(void) {}
void DebugMon_Handler(void) {}
void PendSV_Handler(void) {}

/* 1ms 时基: 只做计数, 不做耗时操作 */
void SysTick_Handler(void)
{
    App_Tick();
}
