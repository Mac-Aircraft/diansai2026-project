#ifndef _BSP_MOTOR_H__
#define _BSP_MOTOR_H__
#include "stdint.h"

void Motor_Init(void);

void Motor_Forward(uint8_t duty);

void Motor_Backward(uint8_t duty);

void Motor_Stop(void);

#endif