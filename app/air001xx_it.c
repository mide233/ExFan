#include "air001xx_it.h"
#include "air001xx_hal.h"
#include "cxx_main.h"

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
    NVIC_SystemReset();
    while (1)
    {
    }
}

void SVC_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
    HAL_IncTick();
}