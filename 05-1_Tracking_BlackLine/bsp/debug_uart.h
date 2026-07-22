#ifndef __DEBUG_UART_H__
#define __DEBUG_UART_H__

#include <stdint.h>
#include "bsp_grayscale.h"

void DebugUART_SendChar(char ch);
void DebugUART_SendString(const char *str);
void DebugUART_SendUInt32(uint32_t value);
void DebugUART_SendInt32(int32_t value);
void DebugUART_SendHex8(uint8_t value);

/* 按OUT1～OUT8顺序打印8位状态 */
void DebugUART_SendGrayBits(uint8_t value);

/* 输出一整行灰度调试信息 */
void DebugUART_PrintGrayscale(const Grayscale_Data_t *data);

#endif