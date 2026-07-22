#include "ti_msp_dl_config.h"
#include "bsp_encoder.h"

#include <stdint.h>

/* =========================================================
 * 当前SysConfig配置
 *
 * 左轮：
 * GPIO Group Name：ENCODER_LEFT
 * PB10：A相
 * PB11：B相
 *
 * 右轮：
 * GPIO Group Name：ENCODER_RIGHT
 * PA26：A相
 * PA27：B相
 * ========================================================= */


/* ================= 宏名称适配 ================= */

/*
 * 根据你当前SysConfig中引脚名称：
 *
 * 左轮生成：
 * ENCODER_LEFT_PB10_PIN
 * ENCODER_LEFT_PB11_PIN
 *
 * 右轮生成：
 * ENCODER_RIGHT_PA26_PIN
 * ENCODER_RIGHT_PA27_PIN
 */

#ifndef ENCODER_LEFT_PORT
#error "Missing ENCODER_LEFT_PORT"
#endif

#ifndef ENCODER_LEFT_PB10_PIN
#error "Missing ENCODER_LEFT_PB10_PIN"
#endif

#ifndef ENCODER_LEFT_PB11_PIN
#error "Missing ENCODER_LEFT_PB11_PIN"
#endif

#ifndef ENCODER_RIGHT_PORT
#error "Missing ENCODER_RIGHT_PORT"
#endif

#ifndef ENCODER_RIGHT_PA26_PIN
#error "Missing ENCODER_RIGHT_PA26_PIN"
#endif

#ifndef ENCODER_RIGHT_PA27_PIN
#error "Missing ENCODER_RIGHT_PA27_PIN"
#endif

/*
 * 给驱动内部建立统一名称。
 */
#define LEFT_ENCODER_PORT      ENCODER_LEFT_PORT
#define LEFT_ENCODER_A_PIN     ENCODER_LEFT_PB10_PIN
#define LEFT_ENCODER_B_PIN     ENCODER_LEFT_PB11_PIN

#define RIGHT_ENCODER_PORT     ENCODER_RIGHT_PORT
#define RIGHT_ENCODER_A_PIN    ENCODER_RIGHT_PA26_PIN
#define RIGHT_ENCODER_B_PIN    ENCODER_RIGHT_PA27_PIN


/*
 * 方向修正。
 *
 * 整车前进时：
 * 左轮为负，就把LEFT_SIGN改成-1；
 * 右轮为负，就把RIGHT_SIGN改成-1或1。
 */
#define LEFT_ENCODER_SIGN      1
#define RIGHT_ENCODER_SIGN    -1


/* ================= 编码器结构体 ================= */

typedef struct
{
    GPIO_Regs *port;

    uint32_t a_pin;
    uint32_t b_pin;

    volatile int32_t count;
    volatile uint32_t irq_count;

    uint8_t last_state;
    int8_t direction_sign;

} EncoderDevice;


/* ================= AB正交转换表 ================= */

/*
 * 状态：
 *
 * bit1 = A
 * bit0 = B
 *
 * 正常变化：
 * 00 → 01 → 11 → 10 → 00
 *
 * 反方向：
 * 00 → 10 → 11 → 01 → 00
 */
static const int8_t g_encoder_table[16] =
{
     0,  1, -1,  0,
    -1,  0,  0,  1,
     1,  0,  0, -1,
     0, -1,  1,  0
};


/* ================= 两路编码器对象 ================= */

static EncoderDevice g_encoder[ENCODER_NUM] =
{
    {
        .port = LEFT_ENCODER_PORT,
        .a_pin = LEFT_ENCODER_A_PIN,
        .b_pin = LEFT_ENCODER_B_PIN,

        .count = 0,
        .irq_count = 0,
        .last_state = 0,

        .direction_sign = LEFT_ENCODER_SIGN
    },

    {
        .port = RIGHT_ENCODER_PORT,
        .a_pin = RIGHT_ENCODER_A_PIN,
        .b_pin = RIGHT_ENCODER_B_PIN,

        .count = 0,
        .irq_count = 0,
        .last_state = 0,

        .direction_sign = RIGHT_ENCODER_SIGN
    }
};


/* ================= 内部函数 ================= */

static uint8_t Encoder_ReadStateInternal(
    const EncoderDevice *encoder)
{
    uint32_t pins;
    uint8_t state = 0U;

    pins = DL_GPIO_readPins(
        encoder->port,
        encoder->a_pin |
        encoder->b_pin);

    if ((pins & encoder->a_pin) != 0U)
    {
        state |= 0x02U;
    }

    if ((pins & encoder->b_pin) != 0U)
    {
        state |= 0x01U;
    }

    return state;
}


static void Encoder_Process(
    EncoderDevice *encoder,
    GPIO_Regs *interrupt_port,
    uint32_t interrupt_status)
{
    uint32_t mask;
    uint8_t current_state;
    uint8_t table_index;
    int8_t step;

    /*
     * 当前端口不是该编码器所在端口，
     * 直接退出。
     */
    if (encoder->port != interrupt_port)
    {
        return;
    }

    mask =
        encoder->a_pin |
        encoder->b_pin;

    /*
     * 当前中断不是该编码器引脚产生。
     */
    if ((interrupt_status & mask) == 0U)
    {
        return;
    }

    current_state =
        Encoder_ReadStateInternal(encoder);

    table_index =
        (uint8_t)(
            (encoder->last_state << 2) |
            current_state);

    step =
        g_encoder_table[table_index];

    encoder->count +=
        (int32_t)step *
        encoder->direction_sign;

    encoder->last_state =
        current_state;

    encoder->irq_count++;
}


/* ================= 初始化 ================= */

void Encoder_Init(void)
{
    uint32_t left_mask;
    uint32_t right_mask;

    left_mask =
        LEFT_ENCODER_A_PIN |
        LEFT_ENCODER_B_PIN;

    right_mask =
        RIGHT_ENCODER_A_PIN |
        RIGHT_ENCODER_B_PIN;


    /* 记录初始AB状态 */
    g_encoder[ENCODER_LEFT].count = 0;
    g_encoder[ENCODER_LEFT].irq_count = 0;

    g_encoder[ENCODER_LEFT].last_state =
        Encoder_ReadStateInternal(
            &g_encoder[ENCODER_LEFT]);


    g_encoder[ENCODER_RIGHT].count = 0;
    g_encoder[ENCODER_RIGHT].irq_count = 0;

    g_encoder[ENCODER_RIGHT].last_state =
        Encoder_ReadStateInternal(
            &g_encoder[ENCODER_RIGHT]);


    /* 清除历史中断标志 */
    DL_GPIO_clearInterruptStatus(
        LEFT_ENCODER_PORT,
        left_mask);

    DL_GPIO_clearInterruptStatus(
        RIGHT_ENCODER_PORT,
        right_mask);


    /* 开启四个编码器引脚中断 */
    DL_GPIO_enableInterrupt(
        LEFT_ENCODER_PORT,
        left_mask);

    DL_GPIO_enableInterrupt(
        RIGHT_ENCODER_PORT,
        right_mask);


    /*
     * GPIOA和GPIOB均属于GROUP1。
     *
     * 你的工程已经生成了ENCODER_LEFT_INT_IRQN，
     * 这里只需要使能一次GROUP1对应NVIC即可。
     */
#ifdef ENCODER_LEFT_INT_IRQN

    NVIC_ClearPendingIRQ(
        ENCODER_LEFT_INT_IRQN);

    NVIC_EnableIRQ(
        ENCODER_LEFT_INT_IRQN);

#else

#error "Missing ENCODER_LEFT_INT_IRQN. Enable GPIO interrupt in SysConfig."

#endif

    __enable_irq();
}


/* ================= 清零接口 ================= */

void Encoder_Clear(
    EncoderChannel channel)
{
    uint32_t primask;

    if (channel >= ENCODER_NUM)
    {
        return;
    }

    primask =
        __get_PRIMASK();

    __disable_irq();

    g_encoder[channel].count = 0;
    g_encoder[channel].irq_count = 0;

    g_encoder[channel].last_state =
        Encoder_ReadStateInternal(
            &g_encoder[channel]);

    if (primask == 0U)
    {
        __enable_irq();
    }
}


void Encoder_ClearAll(void)
{
    Encoder_Clear(
        ENCODER_LEFT);

    Encoder_Clear(
        ENCODER_RIGHT);
}


/* ================= 读取接口 ================= */

int32_t Encoder_GetCount(
    EncoderChannel channel)
{
    if (channel >= ENCODER_NUM)
    {
        return 0;
    }

    return g_encoder[channel].count;
}


uint32_t Encoder_GetIRQCount(
    EncoderChannel channel)
{
    if (channel >= ENCODER_NUM)
    {
        return 0U;
    }

    return g_encoder[channel].irq_count;
}


uint8_t Encoder_GetState(
    EncoderChannel channel)
{
    if (channel >= ENCODER_NUM)
    {
        return 0U;
    }

    return Encoder_ReadStateInternal(
        &g_encoder[channel]);
}


/* =========================================================
 * GPIO组合中断
 *
 * 不再使用：
 *
 * GPIO_MULTIPLE_GPIOA_INT_IIDX
 * GPIO_MULTIPLE_GPIOB_INT_IIDX
 *
 * 因为你的生成文件中没有这两个宏。
 *
 * 进入GROUP1后，直接读取GPIOA和GPIOB状态。
 * ========================================================= */

void GROUP1_IRQHandler(void)
{
    uint32_t status_a;
    uint32_t status_b;

    uint32_t right_mask =
        RIGHT_ENCODER_A_PIN |
        RIGHT_ENCODER_B_PIN;

    uint32_t left_mask =
        LEFT_ENCODER_A_PIN |
        LEFT_ENCODER_B_PIN;


    /*
     * PA26、PA27编号大于15，
     * 所以不能使用0xFFFF。
     */
    status_a =
        DL_GPIO_getEnabledInterruptStatus(
            GPIOA,
            right_mask);

    status_b =
        DL_GPIO_getEnabledInterruptStatus(
            GPIOB,
            left_mask);


    /* 处理GPIOA上的右轮编码器 */
    if ((status_a & right_mask) != 0U)
    {
        Encoder_Process(
            &g_encoder[ENCODER_RIGHT],
            GPIOA,
            status_a);

        DL_GPIO_clearInterruptStatus(
            GPIOA,
            status_a);
    }


    /* 处理GPIOB上的左轮编码器 */
    if ((status_b & left_mask) != 0U)
    {
        Encoder_Process(
            &g_encoder[ENCODER_LEFT],
            GPIOB,
            status_b);

        DL_GPIO_clearInterruptStatus(
            GPIOB,
            status_b);
    }
}
