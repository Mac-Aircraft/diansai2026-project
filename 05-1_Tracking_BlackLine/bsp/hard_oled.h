#ifndef HARD_OLED_H_
#define HARD_OLED_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 兼容原学长驱动中的类型名称，不再依赖 board.h。 */
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;

#define OLED_WIDTH     128U
#define OLED_HEIGHT     64U
#define OLED_CMD         0U
#define OLED_DATA        1U

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);

void OLED_DisPlay_On(void);
void OLED_DisPlay_Off(void);
void OLED_ColorTurn(u8 enable);
void OLED_DisplayTurn(u8 enable);

void OLED_WR_Byte(u8 data, u8 mode);

void OLED_DrawPoint(u8 x, u8 y, u8 mode);
void OLED_ClearPoint(u8 x, u8 y);
void OLED_DrawLine(u8 x1, u8 y1, u8 x2, u8 y2, u8 mode);
void OLED_DrawCircle(u8 x, u8 y, u8 radius);

void OLED_ShowChar(u8 x, u8 y, u8 chr, u8 size, u8 mode);
void OLED_ShowChar6x8(u8 x, u8 y, u8 chr, u8 mode);
void OLED_ShowString(u8 x, u8 y, const u8 *str, u8 size, u8 mode);
void OLED_ShowNum(u8 x, u8 y, u32 num, u8 len, u8 size, u8 mode);
void OLED_ShowSignedNum(u8 x, u8 y, int32_t num, u8 len, u8 size, u8 mode);
void OLED_ShowChinese(u8 x, u8 y, u8 index, u8 size, u8 mode);
void OLED_ScrollDisplay(u8 count, u8 space, u8 mode);
void OLED_ShowPicture(
    u8 x,
    u8 y,
    u8 width,
    u8 height,
    const u8 picture[],
    u8 mode);

#ifdef __cplusplus
}
#endif

#endif /* HARD_OLED_H_ */
