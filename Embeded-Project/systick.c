/* systick.c */
#include "systick.h"
#include "tm4c123gh6pm.h"

static volatile uint32_t g_msTicks = 0;

void SysTick_Init(void) {
    NVIC_ST_CTRL_R = 0;                  /* Disable SysTick during setup */
    NVIC_ST_RELOAD_R = 16000 - 1;        /* 1 ms tick at 16 MHz */
    NVIC_ST_CURRENT_R = 0;               /* Clear current counter */
    NVIC_ST_CTRL_R = 0x05;               /* Enable SysTick with system clock, no IRQ */
}

/* Call frequently in main loop to advance millisecond counter */
static void SysTick_Poll(void) {
    if (NVIC_ST_CTRL_R & 0x00010000) {   /* COUNT flag set every 1 ms */
        g_msTicks++;
    }
}

uint32_t SysTick_GetMs(void) {
    SysTick_Poll();
    return g_msTicks;
}

void SysTick_DelayMs(uint32_t delay_ms) {
    uint32_t start = SysTick_GetMs();
    while ((SysTick_GetMs() - start) < delay_ms) {
        /* Wait */
    }
}