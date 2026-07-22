#ifndef __BSP_GRAYSCALE_H__
#define __BSP_GRAYSCALE_H__

#include <stdint.h>

/*
 * 八路灰度数据结构
 */
typedef struct
{
    /*
     * 八路GPIO原始电平。
     *
     * bit0 = OUT1
     * bit1 = OUT2
     * bit2 = OUT3
     * bit3 = OUT4
     * bit4 = OUT5
     * bit5 = OUT6
     * bit6 = OUT7
     * bit7 = OUT8
     */
    uint8_t raw;

    /*
     * 统一处理后的黑线状态。
     *
     * bit = 1：该传感器检测到黑线
     * bit = 0：该传感器没有检测到黑线
     */
    uint8_t line;

    /* 当前检测到黑线的传感器数量 */
    uint8_t active_count;

    /*
     * 是否至少有一路检测到黑线：
     * 1 = 检测到线
     * 0 = 丢线
     */
    uint8_t line_found;

    /*
     * 循迹位置误差：
     *
     * error < 0：黑线偏向左侧
     * error > 0：黑线偏向右侧
     * error = 0：黑线基本居中
     */
    int16_t error;

} Grayscale_Data_t;


/* 初始化灰度驱动内部状态 */
void Grayscale_Init(void);

/* 读取一次八路GPIO原始电平 */
uint8_t Grayscale_ReadRaw(void);

/* 多次采样并进行多数表决滤波 */
uint8_t Grayscale_ReadRawFiltered(void);

/* 完成一次灰度读取、极性转换和误差计算 */
void Grayscale_Update(Grayscale_Data_t *data);

#endif