/* uart_bt.c */
#include <stdint.h>
#include "uart_bt.h"
#include "tm4c123gh6pm.h"

#define RX_LINE_MAX 64

static char g_rxBuf[RX_LINE_MAX];
static size_t g_rxIdx = 0;

void UART1_BT_Init(void) {
    SYSCTL_RCGCUART_R |= 0x02U;                  /* Enable UART1 clock (bit 1) */
    SYSCTL_RCGCGPIO_R |= 0x02U;                  /* Enable Port B clock (bit 1) */
    while ((SYSCTL_PRUART_R & 0x02U) == 0);
    while ((SYSCTL_PRGPIO_R & 0x02U) == 0);

    UART1_CTL_R &= ~0x01U;                       /* Disable UART1 during config */

    /* 9600 baud at 16 MHz: BRD = 16,000,000 / (16 * 9600) = 104.1667 */
    UART1_IBRD_R = 104;
    UART1_FBRD_R = 11;                           /* round(0.1667 * 64) = 11 */
    UART1_LCRH_R = 0x70U;                        /* 8-bit, no parity, 1 stop, FIFO enabled */
    UART1_CC_R   = 0x0U;                         /* Use system clock */

    /* PB0 = U1Rx, PB1 = U1Tx */
    GPIO_PORTB_AMSEL_R &= ~0x03U;
    GPIO_PORTB_AFSEL_R |=  0x03U;
    GPIO_PORTB_PCTL_R   = (GPIO_PORTB_PCTL_R & ~0x000000FFU) | 0x00000011U;
    GPIO_PORTB_DEN_R   |=  0x03U;

    UART1_CTL_R = 0x301U;                        /* Enable UART1, TXE, RXE */
}

void UART1_BT_SendChar(char c) {
    while ((UART1_FR_R & 0x20U) != 0);           /* Wait while TXFF (TX FIFO Full) is set */
    UART1_DR_R = (uint8_t)c;
}

void UART1_BT_SendString(const char *str) {
    while (*str) {
        UART1_BT_SendChar(*str++);
    }
}

bool UART1_BT_ReadLine(char *outBuf, size_t maxLen) {
    while ((UART1_FR_R & 0x10U) == 0) {          /* While RXFE (RX FIFO Empty) is 0 */
        char c = (char)(UART1_DR_R & 0xFFU);

        if (c == '\r') {
            continue;                            /* Ignore CR in CRLF endings */
        }
        if (c == '\n') {
            g_rxBuf[g_rxIdx] = '\0';
            size_t copyLen = (g_rxIdx < (maxLen - 1U)) ? g_rxIdx : (maxLen - 1U);
            for (size_t i = 0; i < copyLen; i++) {
                outBuf[i] = g_rxBuf[i];
            }
            outBuf[copyLen] = '\0';
            g_rxIdx = 0;
            return (copyLen > 0);                /* Ignore blank lines */
        }
        if (g_rxIdx < (RX_LINE_MAX - 1U)) {
            g_rxBuf[g_rxIdx++] = c;
        } else {
            g_rxIdx = 0;                         /* Reset on overflow */
        }
    }
    return false;
}