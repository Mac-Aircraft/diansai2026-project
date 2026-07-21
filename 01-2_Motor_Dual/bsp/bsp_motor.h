#ifndef __BSP_MOTOR_H__
#define __BSP_MOTOR_H__

#include <stdint.h>

/* PWM最大值，对应 SysConfig 里的 PWM Period Count = 1000 */
#define MOTOR_PWM_MAX    1000

/* 电机编号 */
#define MOTOR_LEFT       0
#define MOTOR_RIGHT      1

void Motor_Init(void);

void Motor_LeftForward(uint16_t duty);
void Motor_LeftBackward(uint16_t duty);
void Motor_LeftStop(void);

void Motor_RightForward(uint16_t duty);
void Motor_RightBackward(uint16_t duty);
void Motor_RightStop(void);

void Motor_Forward(uint16_t leftDuty, uint16_t rightDuty);
void Motor_Backward(uint16_t leftDuty, uint16_t rightDuty);
void Motor_TurnLeft(uint16_t duty);
void Motor_TurnRight(uint16_t duty);
void Motor_Stop(void);

#endif