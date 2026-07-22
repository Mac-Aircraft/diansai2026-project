#include "ti_msp_dl_config.h"
#include "bsp_grayscale.h"

/*
 * 黑线有效电平设置。
 *
 * 这里不是模拟量阈值，而是数字输出的有效电平。
 *
 * 设置为 0：
 *   灰度模块检测到黑线时，OUT输出低电平。
 *
 * 设置为 1：
 *   灰度模块检测到黑线时，OUT输出高电平。
 *
 * 如何确定：
 *   先通过串口观察 raw。
 *   将某一路从白色移到黑线上，看该位由1变0还是由0变1。
 */
#define GRAYSCALE_LINE_ACTIVE_LEVEL    1U

/*
 * 软件多数表决滤波采样次数。
 *
 * 连续读取5次，每一位超过半数为1，最终结果才为1。
 * 作用：减少电机干扰、抖动和临界阈值附近跳变。
 *
 * 注意：这不是反射率阈值。
 */
#define GRAYSCALE_FILTER_SAMPLES       5U

/*
 * 每个传感器的位置权重。
 *
 * 假设安装顺序从小车左侧到右侧为：
 *
 * OUT1 OUT2 OUT3 OUT4 OUT5 OUT6 OUT7 OUT8
 * 左侧                              右侧
 *
 * 中间OUT4和OUT5分别为-500、+500。
 */
static const int16_t g_gray_weight[8] =
{
    -3500,
    -2500,
    -1500,
     -500,
      500,
     1500,
     2500,
     3500
};

/*
 * 记录上一次有效误差。
 *
 * 丢线时暂时返回上一次方向，便于后续循迹程序寻找原来的线。
 * 但正式控制时应额外根据 line_found 判断是否停车或进入寻线。
 */
static int16_t g_last_error = 0;


void Grayscale_Init(void)
{
    /*
     * GPIO输入已经由 SYSCFG_DL_init() 自动初始化。
     * 这里只初始化软件状态。
     */
    g_last_error = 0;
}


/*
 * 读取八路灰度传感器原始GPIO电平。
 *
 * 返回值：
 * bit0 = OUT1原始电平
 * bit1 = OUT2原始电平
 * ...
 * bit7 = OUT8原始电平
 */
uint8_t Grayscale_ReadRaw(void)
{
    uint8_t raw = 0;

    /*
     * 一次读取GPIOA与GPIOB。
     * 读取结果中，被置1的位表示对应GPIO当前为高电平。
     */
    uint32_t porta_value;
    uint32_t portb_value;

    uint32_t porta_mask =
        GRAY_A_OUT1_PIN |
        GRAY_A_OUT2_PIN |
        GRAY_A_OUT4_PIN |
        GRAY_A_OUT5_PIN |
        GRAY_A_OUT6_PIN;

    uint32_t portb_mask =
        GRAY_B_OUT3_PIN |
        GRAY_B_OUT7_PIN |
        GRAY_B_OUT8_PIN;

    porta_value = DL_GPIO_readPins(GRAY_A_PORT, porta_mask);
    portb_value = DL_GPIO_readPins(GRAY_B_PORT, portb_mask);

    /* 将不同GPIO端口重新排列到统一的8位变量中 */

    if (porta_value & GRAY_A_OUT1_PIN)
    {
        raw |= (1U << 0);
    }

    if (porta_value & GRAY_A_OUT2_PIN)
    {
        raw |= (1U << 1);
    }

    if (portb_value & GRAY_B_OUT3_PIN)
    {
        raw |= (1U << 2);
    }

    if (porta_value & GRAY_A_OUT4_PIN)
    {
        raw |= (1U << 3);
    }

    if (porta_value & GRAY_A_OUT5_PIN)
    {
        raw |= (1U << 4);
    }

    if (porta_value & GRAY_A_OUT6_PIN)
    {
        raw |= (1U << 5);
    }

    if (portb_value & GRAY_B_OUT7_PIN)
    {
        raw |= (1U << 6);
    }

    if (portb_value & GRAY_B_OUT8_PIN)
    {
        raw |= (1U << 7);
    }

    return raw;
}


/*
 * 八路输入多数表决滤波。
 *
 * 举例：
 * 某一路连续5次读数为：
 *
 * 1 1 0 1 1
 *
 * 其中1出现4次，超过一半，最终结果取1。
 */
uint8_t Grayscale_ReadRawFiltered(void)
{
    uint8_t bit_count[8] = {0};
    uint8_t result = 0;

    uint8_t sample;
    uint8_t bit;
    uint8_t raw;

    for (sample = 0; sample < GRAYSCALE_FILTER_SAMPLES; sample++)
    {
        raw = Grayscale_ReadRaw();

        for (bit = 0; bit < 8; bit++)
        {
            if (raw & (1U << bit))
            {
                bit_count[bit]++;
            }
        }

        /*
         * 两次采样间隔约10us。
         * 防止所有采样发生在几乎完全相同的瞬间。
         */
        delay_cycles(CPUCLK_FREQ / 100000U);
    }

    for (bit = 0; bit < 8; bit++)
    {
        if (bit_count[bit] > (GRAYSCALE_FILTER_SAMPLES / 2U))
        {
            result |= (1U << bit);
        }
    }

    return result;
}


/*
 * 更新完整灰度数据。
 */
void Grayscale_Update(Grayscale_Data_t *data)
{
    uint8_t bit;
    int32_t weight_sum = 0;

    if (data == 0)
    {
        return;
    }

    /*
     * 第一步：读取滤波后的原始GPIO电平。
     */
    data->raw = Grayscale_ReadRawFiltered();

    /*
     * 第二步：转换成统一含义。
     *
     * 无论模块黑线输出0还是1，转换后统一规定：
     *
     * line某一位 = 1，表示检测到黑线。
     */
#if GRAYSCALE_LINE_ACTIVE_LEVEL == 0U

    data->line = (uint8_t)(~data->raw);

#else

    data->line = data->raw;

#endif

    /*
     * 第三步：计算有多少路检测到黑线，并计算加权位置。
     */
    data->active_count = 0;

    for (bit = 0; bit < 8; bit++)
    {
        if (data->line & (1U << bit))
        {
            weight_sum += g_gray_weight[bit];
            data->active_count++;
        }
    }

    /*
     * 第四步：计算位置误差。
     */
    if (data->active_count > 0)
    {
        data->line_found = 1;

        /*
         * 多路同时检测到黑线时，取权重平均值。
         *
         * 例如OUT4和OUT5同时检测：
         * (-500 + 500) / 2 = 0
         *
         * 表示黑线居中。
         */
        data->error =
            (int16_t)(weight_sum / data->active_count);

        g_last_error = data->error;
    }
    else
    {
        /*
         * 没有任何一路检测到黑线，表示丢线。
         */
        data->line_found = 0;
        data->error = g_last_error;
    }
}