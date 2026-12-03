/* uart_bt.h */
#ifndef UART_BT_H
#define UART_BT_H

#include <stdbool.h>
#include <stddef.h>

void UART1_BT_Init(void);
void UART1_BT_SendChar(char c);
void UART1_BT_SendString(const char *str);

/* Non-blocking line reader: returns true when a full '\n'-terminated line is ready */
bool UART1_BT_ReadLine(char *outBuf, size_t maxLen);

#endif