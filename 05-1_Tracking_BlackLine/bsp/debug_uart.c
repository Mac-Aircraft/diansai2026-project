#include "ti_msp_dl_config.h"
#include "debug_uart.h"


/*
 * 发送一个字符。
 *
 * UART0已经由 SYSCFG_DL_init() 初始化。
 * 这里使用轮询方式发送，不依赖DMA和UART中断。
 */
void DebugUART_SendChar(char ch)
{
    /*
     * 如果发送FIFO已满，则等待。
     */
    while (DL_UART_isTXFIFOFull(UART0_INST))
    {
    }

    DL_UART_transmitData(UART0_INST, (uint8_t)ch);
}


/* 发送以 '\0' 结尾的字符串 */
void DebugUART_SendString(const char *str)
{
    if (str == 0)
    {
        return;
    }

    while (*str != '\0')
    {
        DebugUART_SendChar(*str);
        str++;
    }
}


/* 发送无符号十进制整数 */
void DebugUART_SendUInt32(uint32_t value)
{
    char buffer[10];
    uint8_t length = 0;

    if (value == 0)
    {
        DebugUART_SendChar('0');
        return;
    }

    /*
     * 先逆序保存每一位。
     */
    while ((value > 0) && (length < sizeof(buffer)))
    {
        buffer[length] = (char)('0' + value % 10U);
        value /= 10U;
        length++;
    }

    /*
     * 再倒序发送。
     */
    while (length > 0)
    {
        length--;
        DebugUART_SendChar(buffer[length]);
    }
}


/* 发送有符号十进制整数 */
void DebugUART_SendInt32(int32_t value)
{
    if (value < 0)
    {
        DebugUART_SendChar('-');
        DebugUART_SendUInt32((uint32_t)(-value));
    }
    else
    {
        DebugUART_SendChar('+');
        DebugUART_SendUInt32((uint32_t)value);
    }
}


/* 发送一个8位十六进制数，例如 E7 */
void DebugUART_SendHex8(uint8_t value)
{
    static const char hex_table[] = "0123456789ABCDEF";

    DebugUART_SendChar(hex_table[(value >> 4) & 0x0F]);
    DebugUART_SendChar(hex_table[value & 0x0F]);
}


/*
 * 按物理顺序打印：
 *
 * OUT1 OUT2 OUT3 OUT4 OUT5 OUT6 OUT7 OUT8
 *
 * 注意这里不是传统的bit7到bit0显示，而是OUT1到OUT8。
 */
void DebugUART_SendGrayBits(uint8_t value)
{
    uint8_t bit;

    for (bit = 0; bit < 8; bit++)
    {
        if (value & (1U << bit))
        {
            DebugUART_SendChar('1');
        }
        else
        {
            DebugUART_SendChar('0');
        }

        if (bit < 7)
        {
            DebugUART_SendChar(' ');
        }
    }
}


/*
 * 输出完整调试信息。
 *
 * 输出示例：
 *
 * RAW=1 1 1 0 0 1 1 1
 * LINE=0 0 0 1 1 0 0 0
 * HEX=18 COUNT=2 FOUND=1 ERROR=+0
 */
void DebugUART_PrintGrayscale(const Grayscale_Data_t *data)
{
    if (data == 0)
    {
        return;
    }

    DebugUART_SendString("RAW=");
    DebugUART_SendGrayBits(data->raw);

    DebugUART_SendString("  LINE=");
    DebugUART_SendGrayBits(data->line);

    DebugUART_SendString("  HEX=0x");
    DebugUART_SendHex8(data->line);

    DebugUART_SendString("  COUNT=");
    DebugUART_SendUInt32(data->active_count);

    DebugUART_SendString("  FOUND=");
    DebugUART_SendUInt32(data->line_found);

    DebugUART_SendString("  ERROR=");
    DebugUART_SendInt32(data->error);

    DebugUART_SendString("\r\n");
}