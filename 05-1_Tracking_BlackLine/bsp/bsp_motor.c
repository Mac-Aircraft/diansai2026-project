#include "ti_msp_dl_config.h"
#include "bsp_motor.h"


/*
 * 通道对应关系：
 *
 * 右轮 PWM：PA8  -> TIMA0-C0 -> DL_TIMER_CC_0_INDEX
 * 左轮 PWM：PB12 -> TIMA0-C1 -> DL_TIMER_CC_1_INDEX
 *
 * 左轮方向：
 * LEFT_AIN1  -> PB15
 * LEFT_AIN2  -> PB16
 *
 * 右轮方向：
 * RIGHT_AIN1 -> PB8
 * RIGHT_AIN2 -> PB6
 */

static uint16_t Motor_LimitDuty(uint16_t duty)
{
    if (duty > MOTOR_PWM_MAX)
    {
        duty = MOTOR_PWM_MAX;
    }

    return duty;
}

/* 设置左轮PWM：PB12 / TIMA0-C1 */
static void Motor_SetLeftPWM(uint16_t duty)
{
    duty = Motor_LimitDuty(duty);

    DL_Timer_setCaptureCompareValue(
        MOTOR_PWM_INST,
        duty,
        DL_TIMER_CC_1_INDEX);
}

/* 设置右轮PWM：PA8 / TIMA0-C0 */
static void Motor_SetRightPWM(uint16_t duty)
{
    duty = Motor_LimitDuty(duty);

    DL_Timer_setCaptureCompareValue(
        MOTOR_PWM_INST,
        duty,
        DL_TIMER_CC_0_INDEX);
}

void Motor_Init(void)
{
    /*
     * 如果 SysConfig 里已经勾选 Start Timer，这句理论上可以不写。
     * 但是写上更保险。
     */
    DL_Timer_startCounter(MOTOR_PWM_INST);

    Motor_Stop();
}

/* ================= 左轮控制 ================= */

void Motor_LeftForward(uint16_t duty)
{
    /*
     * 左轮正转：改1反-正
     * AIN1 = 1
     * AIN2 = 0
     */
    DL_GPIO_setPins(MOTOR_DIR_PORT, MOTOR_DIR_LEFT_AIN1_PIN);
    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_LEFT_AIN2_PIN);

    Motor_SetLeftPWM(duty);
}

void Motor_LeftBackward(uint16_t duty)
{
    /*
     * 左轮反转：正
     * AIN1 = 0
     * AIN2 = 1
     */
    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_LEFT_AIN1_PIN);
    DL_GPIO_setPins(MOTOR_DIR_PORT, MOTOR_DIR_LEFT_AIN2_PIN);

    Motor_SetLeftPWM(duty);
}

void Motor_LeftStop(void)
{
    Motor_SetLeftPWM(0);

    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_LEFT_AIN1_PIN);
    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_LEFT_AIN2_PIN);
}

/* ================= 右轮控制 ================= */

void Motor_RightForward(uint16_t duty)
{
    /*
     * 右轮正转：
     * AIN1 = 1
     * AIN2 = 0
     *
     * 如果实际测试发现右轮方向反了，
     * 就把这里的 set/clear 对调。已改
     */
    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_RIGHT_AIN1_PIN);
    DL_GPIO_setPins(MOTOR_DIR_PORT, MOTOR_DIR_RIGHT_AIN2_PIN);

    Motor_SetRightPWM(duty);
}

void Motor_RightBackward(uint16_t duty)
{
    /*
     * 右轮反转：
     * AIN1 = 0
     * AIN2 = 1
     */
    DL_GPIO_setPins(MOTOR_DIR_PORT, MOTOR_DIR_RIGHT_AIN1_PIN);
    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_RIGHT_AIN2_PIN);

    Motor_SetRightPWM(duty);
}

void Motor_RightStop(void)
{
    Motor_SetRightPWM(0);

    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_RIGHT_AIN1_PIN);
    DL_GPIO_clearPins(MOTOR_DIR_PORT, MOTOR_DIR_RIGHT_AIN2_PIN);
}

/* ================= 小车动作封装 ================= */

void Motor_Forward(uint16_t leftDuty, uint16_t rightDuty)
{
    Motor_LeftForward(leftDuty);
    Motor_RightForward(rightDuty);
}

void Motor_Backward(uint16_t leftDuty, uint16_t rightDuty)
{
    Motor_LeftBackward(leftDuty);
    Motor_RightBackward(rightDuty);
}

void Motor_TurnLeft(uint16_t duty)
{
    /*
     * 原地左转：
     * 左轮后退，右轮前进
     */
    Motor_LeftBackward(duty);
    Motor_RightForward(duty);
}

void Motor_TurnRight(uint16_t duty)
{
    /*
     * 原地右转：
     * 左轮前进，右轮后退
     */
    Motor_LeftForward(duty);
    Motor_RightBackward(duty);
}

void Motor_Stop(void)
{
    Motor_LeftStop();
    Motor_RightStop();
}