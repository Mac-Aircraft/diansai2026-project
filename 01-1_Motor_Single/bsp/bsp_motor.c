#include "bsp_motor.h"
#include "ti_msp_dl_config.h"

void Motor_Init(void)
{
    Motor_Stop();
}

void Motor_Forward(uint8_t duty)
{
    DL_GPIO_setPins(GPIOB, AIN1_PIN_15_PIN);
    DL_GPIO_clearPins(GPIOB, AIN2_PIN_16_PIN);

    DL_Timer_setCaptureCompareValue(
        PWM_MOTOR_INST,
        duty,
        DL_TIMER_CC_0_INDEX);
}

void Motor_Backward(uint8_t duty)
{
    DL_GPIO_clearPins(GPIOB, AIN1_PIN_15_PIN);
    DL_GPIO_setPins(GPIOB, AIN2_PIN_16_PIN);

    DL_Timer_setCaptureCompareValue(
        PWM_MOTOR_INST,
        duty,
        DL_TIMER_CC_0_INDEX);
}

void Motor_Stop(void)
{
    DL_Timer_setCaptureCompareValue(
        PWM_MOTOR_INST,
        0,
        DL_TIMER_CC_0_INDEX);

    DL_GPIO_clearPins(GPIOB, AIN1_PIN_15_PIN);
    DL_GPIO_clearPins(GPIOB, AIN2_PIN_16_PIN);
}