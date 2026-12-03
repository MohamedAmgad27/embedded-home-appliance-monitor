/* gpio_hal.c */
#include "gpio_hal.h"
#include "systick.h"
#include "tm4c123gh6pm.h"

#define PIN_LAMP    0x04U   /* PA2 */
#define PIN_PLUG    0x08U   /* PA3 */
#define PIN_DOOR    0x10U   /* PA4 */

static bool g_lampState = false;
static bool g_plugState = false;

void GPIO_HAL_Init(void) {
    SYSCTL_RCGCGPIO_R |= 0x21U;                  /* Enable Port A (bit 0) and Port F (bit 5) */
    while ((SYSCTL_PRGPIO_R & 0x21U) != 0x21U);  /* Wait for clocks to stabilize */

    /* Port A: PA2, PA3 outputs; PA4 input with internal pull-up */
    GPIO_PORTA_AMSEL_R &= ~(PIN_LAMP | PIN_PLUG | PIN_DOOR);
    GPIO_PORTA_AFSEL_R &= ~(PIN_LAMP | PIN_PLUG | PIN_DOOR);
    GPIO_PORTA_DIR_R   |=  (PIN_LAMP | PIN_PLUG);
    GPIO_PORTA_DIR_R   &= ~PIN_DOOR;
    GPIO_PORTA_PUR_R   |=  PIN_DOOR;             /* Pull-up for switch wired to GND */
    GPIO_PORTA_DEN_R   |=  (PIN_LAMP | PIN_PLUG | PIN_DOOR);

    /* Port F: PF1, PF2, PF3 outputs for visual verification */
    GPIO_PORTF_DIR_R   |= 0x0EU;
    GPIO_PORTF_DEN_R   |= 0x0EU;
    GPIO_PORTF_DATA_R  &= ~0x0EU;

    /* Default relays to OFF at startup */
    Relay_SetLamp(false);
    Relay_SetPlug(false);
}

void Relay_SetLamp(bool on) {
    g_lampState = on;
#if RELAY_ACTIVE_LOW
    if (on) GPIO_PORTA_DATA_R &= ~PIN_LAMP;
    else    GPIO_PORTA_DATA_R |=  PIN_LAMP;
#else
    if (on) GPIO_PORTA_DATA_R |=  PIN_LAMP;
    else    GPIO_PORTA_DATA_R &= ~PIN_LAMP;
#endif
}

void Relay_SetPlug(bool on) {
    g_plugState = on;
#if RELAY_ACTIVE_LOW
    if (on) GPIO_PORTA_DATA_R &= ~PIN_PLUG;
    else    GPIO_PORTA_DATA_R |=  PIN_PLUG;
#else
    if (on) GPIO_PORTA_DATA_R |=  PIN_PLUG;
    else    GPIO_PORTA_DATA_R &= ~PIN_PLUG;
#endif
}

bool Relay_GetLamp(void) { return g_lampState; }
bool Relay_GetPlug(void) { return g_plugState; }

bool Door_ReadDebounced(void) {
    static bool stableState = false;
    static bool lastRaw = false;
    static uint32_t lastChangeMs = 0;

    /* PA4 == 0 when magnet closes switch to GND (CLOSED); PA4 != 0 when OPEN */
    bool rawOpen = ((GPIO_PORTA_DATA_R & PIN_DOOR) != 0);

    if (rawOpen != lastRaw) {
        lastRaw = rawOpen;
        lastChangeMs = SysTick_GetMs();
    } else if ((SysTick_GetMs() - lastChangeMs) >= 30U) {
        stableState = rawOpen;
    }
    return stableState;
}

void DebugLED_Set(uint8_t mask) {
    GPIO_PORTF_DATA_R = (GPIO_PORTF_DATA_R & ~0x0EU) | (mask & 0x0EU);
}