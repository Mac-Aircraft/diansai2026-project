#ifndef BSP_ENCODER_H_
#define BSP_ENCODER_H_

#include <stdint.h>

/*
 * MG513XP28：
 * 12 PPR × AB四倍频 × 28减速比
 * = 1344计数/输出轴一圈
 */
#define ENCODER_COUNTS_PER_REV    1344L

typedef enum
{
    ENCODER_LEFT = 0,
    ENCODER_RIGHT,
    ENCODER_NUM
} EncoderChannel;

/* 必须在SYSCFG_DL_init()之后调用 */
void Encoder_Init(void);

void Encoder_Clear(EncoderChannel channel);
void Encoder_ClearAll(void);

int32_t Encoder_GetCount(EncoderChannel channel);
uint32_t Encoder_GetIRQCount(EncoderChannel channel);
uint8_t Encoder_GetState(EncoderChannel channel);

#endif /* BSP_ENCODER_H_ */