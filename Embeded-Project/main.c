/* main.c - Phase 5 Complete Integrated Firmware */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "systick.h"
#include "gpio_hal.h"
#include "adc_temp.h"
#include "uart_bt.h"

static int   g_tempLimit   = 30;
static bool  g_alarmActive = false;
static float g_latestTemp  = 0.0f;

static void Send_Ack(const char *cmd) {
    UART1_BT_SendString("ACK:");
    UART1_BT_SendString(cmd);
    UART1_BT_SendString("\n");
}

static void Send_TempAndAlarm(float tempC) {
    char txBuf[32];
    snprintf(txBuf, sizeof(txBuf), "TEMP:%.1f\n", tempC);
    UART1_BT_SendString(txBuf);

    bool newAlarm = (tempC > (float)g_tempLimit);
    if (newAlarm != g_alarmActive) {
        g_alarmActive = newAlarm;
        UART1_BT_SendString(g_alarmActive ? "ALARM:1\n" : "ALARM:0\n");
    }
}

static void Send_FullStatus(bool doorOpen) {
    char txBuf[32];
    snprintf(txBuf, sizeof(txBuf), "LAMP:%d\n", Relay_GetLamp() ? 1 : 0);
    UART1_BT_SendString(txBuf);

    snprintf(txBuf, sizeof(txBuf), "PLUG:%d\n", Relay_GetPlug() ? 1 : 0);
    UART1_BT_SendString(txBuf);

    UART1_BT_SendString(doorOpen ? "DOOR:OPEN\n" : "DOOR:CLOSED\n");

    snprintf(txBuf, sizeof(txBuf), "TEMP:%.1f\n", g_latestTemp);
    UART1_BT_SendString(txBuf);

    snprintf(txBuf, sizeof(txBuf), "ALARM:%d\n", g_alarmActive ? 1 : 0);
    UART1_BT_SendString(txBuf);
}

static void Process_Command(const char *cmd, bool doorOpen) {
    if (strcmp(cmd, "LAMP:1") == 0) {
        Relay_SetLamp(true);
        Send_Ack(cmd);
    } else if (strcmp(cmd, "LAMP:0") == 0) {
        Relay_SetLamp(false);
        Send_Ack(cmd);
    } else if (strcmp(cmd, "PLUG:1") == 0) {
        Relay_SetPlug(true);
        Send_Ack(cmd);
    } else if (strcmp(cmd, "PLUG:0") == 0) {
        Relay_SetPlug(false);
        Send_Ack(cmd);
    } else if (strncmp(cmd, "LIMIT:", 6) == 0) {
        int newLimit = atoi(&cmd[6]);
        if (newLimit > 0 && newLimit < 150) {
            g_tempLimit = newLimit;
            Send_Ack(cmd);
            /* Re-evaluate alarm immediately against the new limit */
            bool newAlarm = (g_latestTemp > (float)g_tempLimit);
            if (newAlarm != g_alarmActive) {
                g_alarmActive = newAlarm;
                UART1_BT_SendString(g_alarmActive ? "ALARM:1\n" : "ALARM:0\n");
            }
        }
    } else if (strcmp(cmd, "STATUS?") == 0) {
        Send_FullStatus(doorOpen);
    }
}

int main(void) {
    char cmd[64];

    SysTick_Init();
    GPIO_HAL_Init();
    ADC_Temp_Init();
    UART1_BT_Init();

    /* Initialize baseline sensor states */
    bool lastDoorOpen = Door_ReadDebounced();
    g_latestTemp = ADC_Temp_ReadCelsius();
    g_alarmActive = (g_latestTemp > (float)g_tempLimit);

    uint32_t lastTempTickMs = SysTick_GetMs();

    while (1) {
        uint32_t nowMs = SysTick_GetMs();

        /* 1. Continuous debounced door monitoring -> transmit only on state change */
        bool currentDoorOpen = Door_ReadDebounced();
        if (currentDoorOpen != lastDoorOpen) {
            lastDoorOpen = currentDoorOpen;
            UART1_BT_SendString(currentDoorOpen ? "DOOR:OPEN\n" : "DOOR:CLOSED\n");
        }

        /* 2. Periodic 1-second temperature broadcast & alarm threshold check */
        if ((nowMs - lastTempTickMs) >= 1000U) {
            lastTempTickMs = nowMs;
            g_latestTemp = ADC_Temp_ReadCelsius();
            Send_TempAndAlarm(g_latestTemp);
            DebugLED_Set(g_alarmActive ? 0x02U : 0x08U);
        }

        /* 3. Non-blocking Bluetooth command reception */
        if (UART1_BT_ReadLine(cmd, sizeof(cmd))) {
            Process_Command(cmd, currentDoorOpen);
        }
    }
}