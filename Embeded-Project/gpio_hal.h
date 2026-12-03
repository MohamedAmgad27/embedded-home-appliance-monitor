/* gpio_hal.h */
#ifndef GPIO_HAL_H
#define GPIO_HAL_H

#include <stdint.h>
#include <stdbool.h>

/* Set to 1 if your 5V relay module triggers on LOW (common on SRD-05VDC-SL-C boards), 0 if active-HIGH */
#define RELAY_ACTIVE_LOW   1

void GPIO_HAL_Init(void);
void Relay_SetLamp(bool on);
void Relay_SetPlug(bool on);
bool Relay_GetLamp(void);
bool Relay_GetPlug(void);

/* Returns true if door is OPEN, false if CLOSED (with 30 ms debounce) */
bool Door_ReadDebounced(void);

/* Onboard LaunchPad LEDs for phase testing (PF1=Red, PF2=Blue, PF3=Green) */
void DebugLED_Set(uint8_t mask);

#endif