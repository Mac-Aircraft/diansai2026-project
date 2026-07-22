#include "ti_msp_dl_config.h"
#include "hard_oled.h"
#include "oledfont.h"

#include <stdbool.h>
#include <stdint.h>

/*
 * SysConfig 中 I2C 实例的 Name 必须填写 I2C_OLED，
 * 才会生成 I2C_OLED_INST。
 */
#ifndef I2C_OLED_INST
#error "I2C_OLED_INST is undefined. Set the SysConfig I2C instance Name to I2C_OLED."
#endif

#define OLED_I2C_ADDRESS          0x3CU
#define OLED_I2C_TIMEOUT_LOOPS    200000UL
#define OLED_GRAM_WIDTH           144U
#define OLED_PAGE_COUNT             8U

/*
 * 前 128 列对应实际屏幕；额外 16 列供滚动显示函数临时使用。
 */
static u8 OLED_GRAM[OLED_GRAM_WIDTH][OLED_PAGE_COUNT];

static bool OLED_I2C_WaitIdle(void)
{
    uint32_t timeout = OLED_I2C_TIMEOUT_LOOPS;

    while (((DL_I2C_getControllerStatus(I2C_OLED_INST) &
             DL_I2C_CONTROLLER_STATUS_IDLE) == 0U) &&
           (timeout > 0U)) {
        timeout--;
    }

    return (timeout > 0U);
}

static void OLED_DelayMs(uint32_t ms)
{
    while (ms > 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
        ms--;
    }
}

static u32 OLED_Pow(u8 base, u8 exponent)
{
    u32 result = 1U;

    while (exponent > 0U) {
        result *= base;
        exponent--;
    }

    return result;
}

/* 发送一个命令或一个显示数据字节。 */
void OLED_WR_Byte(u8 data, u8 mode)
{
    uint8_t tx_buffer[2];

    tx_buffer[0] = (mode == OLED_DATA) ? 0x40U : 0x00U;
    tx_buffer[1] = data;

    if (!OLED_I2C_WaitIdle()) {
        return;
    }

    DL_I2C_flushControllerTXFIFO(I2C_OLED_INST);
    DL_I2C_fillControllerTXFIFO(I2C_OLED_INST, tx_buffer, 2U);

    DL_I2C_startControllerTransfer(
        I2C_OLED_INST,
        OLED_I2C_ADDRESS,
        DL_I2C_CONTROLLER_DIRECTION_TX,
        2U);

    (void) OLED_I2C_WaitIdle();
}

void OLED_ColorTurn(u8 enable)
{
    OLED_WR_Byte((enable == 0U) ? 0xA6U : 0xA7U, OLED_CMD);
}

void OLED_DisplayTurn(u8 enable)
{
    if (enable == 0U) {
        OLED_WR_Byte(0xC8U, OLED_CMD);
        OLED_WR_Byte(0xA1U, OLED_CMD);
    } else {
        OLED_WR_Byte(0xC0U, OLED_CMD);
        OLED_WR_Byte(0xA0U, OLED_CMD);
    }
}

void OLED_DisPlay_On(void)
{
    OLED_WR_Byte(0x8DU, OLED_CMD);
    OLED_WR_Byte(0x14U, OLED_CMD);
    OLED_WR_Byte(0xAFU, OLED_CMD);
}

void OLED_DisPlay_Off(void)
{
    OLED_WR_Byte(0x8DU, OLED_CMD);
    OLED_WR_Byte(0x10U, OLED_CMD);
    OLED_WR_Byte(0xAEU, OLED_CMD);
}

void OLED_Refresh(void)
{
    u8 page;
    u8 column;

    for (page = 0U; page < OLED_PAGE_COUNT; page++) {
        OLED_WR_Byte((u8) (0xB0U + page), OLED_CMD);
        OLED_WR_Byte(0x00U, OLED_CMD);
        OLED_WR_Byte(0x10U, OLED_CMD);

        for (column = 0U; column < OLED_WIDTH; column++) {
            OLED_WR_Byte(OLED_GRAM[column][page], OLED_DATA);
        }
    }
}

void OLED_Clear(void)
{
    u16 x;
    u8 page;

    for (page = 0U; page < OLED_PAGE_COUNT; page++) {
        for (x = 0U; x < OLED_GRAM_WIDTH; x++) {
            OLED_GRAM[x][page] = 0U;
        }
    }

    OLED_Refresh();
}

void OLED_DrawPoint(u8 x, u8 y, u8 mode)
{
    u8 page;
    u8 bit;
    u8 mask;

    if ((x >= OLED_GRAM_WIDTH) || (y >= OLED_HEIGHT)) {
        return;
    }

    page = y / 8U;
    bit  = y % 8U;
    mask = (u8) (1U << bit);

    if (mode != 0U) {
        OLED_GRAM[x][page] |= mask;
    } else {
        OLED_GRAM[x][page] &= (u8) (~mask);
    }
}

void OLED_ClearPoint(u8 x, u8 y)
{
    OLED_DrawPoint(x, y, 0U);
}

void OLED_DrawLine(u8 x1, u8 y1, u8 x2, u8 y2, u8 mode)
{
    int x_error = 0;
    int y_error = 0;
    int delta_x = (int) x2 - (int) x1;
    int delta_y = (int) y2 - (int) y1;
    int increment_x;
    int increment_y;
    int distance;
    int row = x1;
    int column = y1;
    u16 step;

    if (delta_x > 0) {
        increment_x = 1;
    } else if (delta_x == 0) {
        increment_x = 0;
    } else {
        increment_x = -1;
        delta_x = -delta_x;
    }

    if (delta_y > 0) {
        increment_y = 1;
    } else if (delta_y == 0) {
        increment_y = 0;
    } else {
        increment_y = -1;
        delta_y = -delta_y;
    }

    distance = (delta_x > delta_y) ? delta_x : delta_y;

    for (step = 0U; step <= (u16) distance; step++) {
        OLED_DrawPoint((u8) row, (u8) column, mode);

        x_error += delta_x;
        y_error += delta_y;

        if (x_error > distance) {
            x_error -= distance;
            row += increment_x;
        }

        if (y_error > distance) {
            y_error -= distance;
            column += increment_y;
        }
    }
}

void OLED_DrawCircle(u8 x, u8 y, u8 radius)
{
    int a = 0;
    int b = radius;
    int distance;

    while ((2 * b * b) >= ((int) radius * radius)) {
        OLED_DrawPoint((u8) (x + a), (u8) (y - b), 1U);
        OLED_DrawPoint((u8) (x - a), (u8) (y - b), 1U);
        OLED_DrawPoint((u8) (x - a), (u8) (y + b), 1U);
        OLED_DrawPoint((u8) (x + a), (u8) (y + b), 1U);
        OLED_DrawPoint((u8) (x + b), (u8) (y + a), 1U);
        OLED_DrawPoint((u8) (x + b), (u8) (y - a), 1U);
        OLED_DrawPoint((u8) (x - b), (u8) (y - a), 1U);
        OLED_DrawPoint((u8) (x - b), (u8) (y + a), 1U);

        a++;
        distance = (a * a + b * b) - ((int) radius * radius);

        if (distance > 0) {
            b--;
            a--;
        }
    }
}

void OLED_ShowChar(u8 x, u8 y, u8 chr, u8 size, u8 mode)
{
    u8 i;
    u8 bit;
    u8 data;
    u8 byte_count;
    u8 char_index;
    u8 x_start = x;
    u8 y_start = y;

    if ((chr < (u8) ' ') || (chr > (u8) '~')) {
        return;
    }

    if (size == 8U) {
        byte_count = 6U;
    } else {
        byte_count = (u8) ((size / 8U + ((size % 8U) ? 1U : 0U)) *
                           (size / 2U));
    }

    char_index = (u8) (chr - (u8) ' ');

    for (i = 0U; i < byte_count; i++) {
        if (size == 8U) {
            data = asc2_0806[char_index][i];
        } else if (size == 12U) {
            data = asc2_1206[char_index][i];
        } else if (size == 16U) {
            data = asc2_1608[char_index][i];
        } else if (size == 24U) {
            data = asc2_2412[char_index][i];
        } else {
            return;
        }

        for (bit = 0U; bit < 8U; bit++) {
            OLED_DrawPoint(x, y, (data & 0x01U) ? mode : (u8) (!mode));
            data >>= 1U;
            y++;
        }

        x++;

        if ((size != 8U) && ((u8) (x - x_start) == (u8) (size / 2U))) {
            x = x_start;
            y_start = (u8) (y_start + 8U);
        }

        y = y_start;
    }
}

void OLED_ShowChar6x8(u8 x, u8 y, u8 chr, u8 mode)
{
    OLED_ShowChar(x, y, chr, 8U, mode);
}

void OLED_ShowString(u8 x, u8 y, const u8 *str, u8 size, u8 mode)
{
    if (str == (const u8 *) 0) {
        return;
    }

    while ((*str >= (u8) ' ') && (*str <= (u8) '~')) {
        OLED_ShowChar(x, y, *str, size, mode);
        x = (u8) (x + ((size == 8U) ? 6U : (size / 2U)));
        str++;
    }
}

void OLED_ShowNum(u8 x, u8 y, u32 num, u8 len, u8 size, u8 mode)
{
    u8 index;
    u8 digit;
    u8 spacing = (size == 8U) ? 2U : 0U;

    for (index = 0U; index < len; index++) {
        digit = (u8) ((num / OLED_Pow(10U, (u8) (len - index - 1U))) % 10U);
        OLED_ShowChar(
            (u8) (x + (size / 2U + spacing) * index),
            y,
            (u8) ('0' + digit),
            size,
            mode);
    }
}

void OLED_ShowSignedNum(u8 x, u8 y, int32_t num, u8 len, u8 size, u8 mode)
{
    uint32_t magnitude;
    u8 char_width = (size == 8U) ? 6U : (size / 2U);

    if (num < 0) {
        OLED_ShowChar(x, y, (u8) '-', size, mode);
        magnitude = (uint32_t) (-(int64_t) num);
    } else {
        OLED_ShowChar(x, y, (u8) '+', size, mode);
        magnitude = (uint32_t) num;
    }

    OLED_ShowNum((u8) (x + char_width), y, magnitude, len, size, mode);
}

void OLED_ShowChinese(u8 x, u8 y, u8 index, u8 size, u8 mode)
{
    u8 bit;
    u8 data;
    u8 x_start = x;
    u8 y_start = y;
    u16 i;
    u16 byte_count = (u16) ((size / 8U + ((size % 8U) ? 1U : 0U)) * size);

    for (i = 0U; i < byte_count; i++) {
        if (size == 16U) {
            data = Hzk1[index][i];
        } else if (size == 24U) {
            data = Hzk2[index][i];
        } else if (size == 32U) {
            data = Hzk3[index][i];
        } else if (size == 64U) {
            data = Hzk4[index][i];
        } else {
            return;
        }

        for (bit = 0U; bit < 8U; bit++) {
            OLED_DrawPoint(x, y, (data & 0x01U) ? mode : (u8) (!mode));
            data >>= 1U;
            y++;
        }

        x++;

        if ((x - x_start) == size) {
            x = x_start;
            y_start = (u8) (y_start + 8U);
        }

        y = y_start;
    }
}

void OLED_ScrollDisplay(u8 count, u8 space, u8 mode)
{
    u8 x;
    u8 page;
    u8 char_index = 0U;
    u8 column_count = 0U;
    u8 repeat;

    if (count == 0U) {
        return;
    }

    while (1) {
        if (column_count == 0U) {
            OLED_ShowChinese(128U, 24U, char_index, 16U, mode);
            char_index++;
        }

        if (char_index == count) {
            for (repeat = 0U; repeat < (u8) (16U * space); repeat++) {
                for (x = 1U; x < OLED_GRAM_WIDTH; x++) {
                    for (page = 0U; page < OLED_PAGE_COUNT; page++) {
                        OLED_GRAM[x - 1U][page] = OLED_GRAM[x][page];
                    }
                }
                OLED_Refresh();
            }
            char_index = 0U;
        }

        column_count++;
        if (column_count == 16U) {
            column_count = 0U;
        }

        for (x = 1U; x < OLED_GRAM_WIDTH; x++) {
            for (page = 0U; page < OLED_PAGE_COUNT; page++) {
                OLED_GRAM[x - 1U][page] = OLED_GRAM[x][page];
            }
        }

        OLED_Refresh();
    }
}

void OLED_ShowPicture(
    u8 x,
    u8 y,
    u8 width,
    u8 height,
    const u8 picture[],
    u8 mode)
{
    u16 picture_index = 0U;
    u8 column;
    u8 page;
    u8 data;
    u8 bit;
    u8 x_start = x;
    u8 y_start = y;
    u8 page_count;

    if (picture == (const u8 *) 0) {
        return;
    }

    page_count = (u8) (height / 8U + ((height % 8U) ? 1U : 0U));

    for (page = 0U; page < page_count; page++) {
        for (column = 0U; column < width; column++) {
            data = picture[picture_index++];

            for (bit = 0U; bit < 8U; bit++) {
                OLED_DrawPoint(x, y, (data & 0x01U) ? mode : (u8) (!mode));
                data >>= 1U;
                y++;
            }

            x++;

            if ((x - x_start) == width) {
                x = x_start;
                y_start = (u8) (y_start + 8U);
            }

            y = y_start;
        }
    }
}

void OLED_Init(void)
{
    /* 上电后给 OLED 内部电源和电荷泵留出稳定时间。 */
    OLED_DelayMs(20U);

    OLED_WR_Byte(0xAEU, OLED_CMD);
    OLED_WR_Byte(0x00U, OLED_CMD);
    OLED_WR_Byte(0x10U, OLED_CMD);
    OLED_WR_Byte(0x40U, OLED_CMD);
    OLED_WR_Byte(0x81U, OLED_CMD);
    OLED_WR_Byte(0xCFU, OLED_CMD);
    OLED_WR_Byte(0xA1U, OLED_CMD);
    OLED_WR_Byte(0xC8U, OLED_CMD);
    OLED_WR_Byte(0xA6U, OLED_CMD);
    OLED_WR_Byte(0xA8U, OLED_CMD);
    OLED_WR_Byte(0x3FU, OLED_CMD);
    OLED_WR_Byte(0xD3U, OLED_CMD);
    OLED_WR_Byte(0x00U, OLED_CMD);
    OLED_WR_Byte(0xD5U, OLED_CMD);
    OLED_WR_Byte(0x80U, OLED_CMD);
    OLED_WR_Byte(0xD9U, OLED_CMD);
    OLED_WR_Byte(0xF1U, OLED_CMD);
    OLED_WR_Byte(0xDAU, OLED_CMD);
    OLED_WR_Byte(0x12U, OLED_CMD);
    OLED_WR_Byte(0xDBU, OLED_CMD);
    OLED_WR_Byte(0x30U, OLED_CMD);
    OLED_WR_Byte(0x20U, OLED_CMD);
    OLED_WR_Byte(0x02U, OLED_CMD);
    OLED_WR_Byte(0x8DU, OLED_CMD);
    OLED_WR_Byte(0x14U, OLED_CMD);

    OLED_Clear();
    OLED_WR_Byte(0xAFU, OLED_CMD);
}
