/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "ti_msp_dl_config.h"

#include "bsp/bsp_motor.h"
#include "bsp/bsp_grayscale.h"

#include <stdint.h>

/*
 * 你的PWM比较值特性：
 *
 * CMP越小，电机越快
 * CMP越大，电机越慢
 */

/* 直线运行时的基础CMP，约30RPM */
#define BASE_CMP                900

/* CMP安全范围 */
#define CMP_MIN                 650
#define CMP_MAX                 980

/*
 * 灰度循迹PD参数。
 *
 * error范围约为：
 * -3500 ~ +3500
 */
#define LINE_KP                 0.025f
#define LINE_KD                 0.040f

/* 最大转向修正量 */
#define TURN_MAX                150

/* 中间死区，防止小范围抖动 */
#define ERROR_DEADBAND          600

/* 丢线时的寻线修正量 */
#define LOST_TURN               120

/*
 * 正常设为1。
 * 检测到左侧黑线却向右转时，改成-1。
 */
#define LINE_DIRECTION          1.0f


/* Watch窗口调试变量 */
volatile uint8_t DebugGrayRaw = 0;
volatile uint8_t DebugGrayLine = 0;
volatile uint8_t DebugLineFound = 0;
volatile uint8_t DebugActiveCount = 0;

volatile int16_t DebugLineError = 0;

volatile int32_t DebugTurn = 0;
volatile int32_t DebugLeftCMP = BASE_CMP;
volatile int32_t DebugRightCMP = BASE_CMP;


/* 整数限幅 */
static int32_t LimitInt32(
    int32_t value,
    int32_t minimum,
    int32_t maximum)
{
    if (value > maximum)
    {
        value = maximum;
    }
    else if (value < minimum)
    {
        value = minimum;
    }

    return value;
}


int main(void)
{
    Grayscale_Data_t gray = {0};

    int16_t error = 0;
    int16_t last_error = 0;

    int32_t derivative;
    int32_t turn;

    int32_t left_cmp;
    int32_t right_cmp;


    /* 外设初始化 */
    SYSCFG_DL_init();

    Motor_Init();
    Grayscale_Init();


    /* 初始低速直行 */
    Motor_Forward(
        BASE_CMP,
        BASE_CMP);


    while (1)
    {
        /* 读取八路灰度并计算黑线位置误差 */
        Grayscale_Update(
            &gray);


        /* 保存调试数据 */
        DebugGrayRaw =
            gray.raw;

        DebugGrayLine =
            gray.line;

        DebugLineFound =
            gray.line_found;

        DebugActiveCount =
            gray.active_count;

        DebugLineError =
            gray.error;


        /*
         * 检测到黑线。
         */
        if (gray.line_found != 0U)
        {
            error =
                gray.error;


            /*
             * 大面积黑线或十字区域：
             * 暂时直行通过。
             */
            if (gray.active_count >= 6U)
            {
                error = 0;
            }


            /*
             * 黑线接近中间：
             * 不进行小幅频繁修正。
             */
            if ((error >= -ERROR_DEADBAND) &&
                (error <= ERROR_DEADBAND))
            {
                error = 0;
            }


            /* 灰度PD */
            derivative =
                (int32_t)error -
                (int32_t)last_error;

            turn =
                (int32_t)(
                    LINE_DIRECTION *
                    (
                        LINE_KP *
                        (float)error +
                        LINE_KD *
                        (float)derivative
                    )
                );


            turn =
                LimitInt32(
                    turn,
                    -TURN_MAX,
                    TURN_MAX);


            /*
             * error < 0：黑线在左边
             *
             * 此时turn < 0：
             *
             * 左CMP增大，左轮减速；
             * 右CMP减小，右轮加速；
             * 小车向左转。
             *
             * error > 0时反之。
             */
            left_cmp =
                BASE_CMP -
                turn;

            right_cmp =
                BASE_CMP +
                turn;


            left_cmp =
                LimitInt32(
                    left_cmp,
                    CMP_MIN,
                    CMP_MAX);

            right_cmp =
                LimitInt32(
                    right_cmp,
                    CMP_MIN,
                    CMP_MAX);


            Motor_Forward(
                (uint16_t)left_cmp,
                (uint16_t)right_cmp);


            last_error =
                error;
        }
        else
        {
            /*
             * 没有检测到黑线：
             * 根据最后一次看到黑线的方向继续寻线。
             */

            if (last_error < 0)
            {
                /*
                 * 最后一次黑线在左侧：
                 * 继续向左寻找。
                 */
                left_cmp =
                    BASE_CMP +
                    LOST_TURN;

                right_cmp =
                    BASE_CMP -
                    LOST_TURN;
            }
            else if (last_error > 0)
            {
                /*
                 * 最后一次黑线在右侧：
                 * 继续向右寻找。
                 */
                left_cmp =
                    BASE_CMP -
                    LOST_TURN;

                right_cmp =
                    BASE_CMP +
                    LOST_TURN;
            }
            else
            {
                /*
                 * 上电时还没有找到过黑线：
                 * 先缓慢直行寻找。
                 */
                left_cmp =
                    BASE_CMP;

                right_cmp =
                    BASE_CMP;
            }


            left_cmp =
                LimitInt32(
                    left_cmp,
                    CMP_MIN,
                    CMP_MAX);

            right_cmp =
                LimitInt32(
                    right_cmp,
                    CMP_MIN,
                    CMP_MAX);


            Motor_Forward(
                (uint16_t)left_cmp,
                (uint16_t)right_cmp);
        }


        DebugTurn =
            turn;

        DebugLeftCMP =
            left_cmp;

        DebugRightCMP =
            right_cmp;


        /*
         * 约2ms执行一次循迹控制。
         */
        delay_cycles(
            CPUCLK_FREQ /
            500U);
    }
}