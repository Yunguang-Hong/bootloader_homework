#include <stdint.h>
#include <string.h>
#include "stm32f4xx.h"
#include "timer_tick.h"

// 使用 TIM3 作为系统计时器
// 对于 84MHz 系统时钟，预分频器设置为 83 可以得到 1MHz 的计数器时钟 对应1us
#define TIMER_PRESCALER 83      // 直接设置为 83（不是 84！）
#define TIMER_PERIOD    0x03E7  // 999,1ms进入中断一次

static volatile uint32_t timer_overflow_count = 0;

static timer_periodic_callback_t periodic_callback; //回调函数状态变量声明

/**
 * @brief 初始化TIM3作为系统计时器
 */
void timer_tick_init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 启用TIM3时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    // 配置TIM3为基础定时器
    TIM_TimeBaseStructure.TIM_Period = TIMER_PERIOD;
    TIM_TimeBaseStructure.TIM_Prescaler = TIMER_PRESCALER;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);

    // 启用TIM3更新中断
    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);

    // 配置TIM3中断
    NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // 启用TIM3
    TIM_Cmd(TIM3, ENABLE);
}

/**
 * @brief 获取当前系统时间（微秒）
 *
 * @return uint64_t 从系统启动以来的微秒数
 */
 uint64_t timer_now(void)
{
    uint32_t overflow, counter;
    uint64_t now;

    // 防止在读取过程中发生中断
    do {
        overflow = timer_overflow_count;
        counter = TIM3->CNT;
    } while (overflow != timer_overflow_count);

    // 计算总时间 = 溢出次数 * (周期+1) + 当前计数值
    now = (uint64_t)overflow * (TIMER_PERIOD + 1) + counter;
    return now;
}

/**
 * @brief 获取系统运行时间（微秒）
 *
 * @return uint64_t 从系统启动以来的微秒数
 */
 uint64_t timer_get_us(void)
{
    return timer_now();
}

/**
 * @brief 获取系统运行时间（毫秒）
 *
 * @return uint64_t 从系统启动以来的毫秒数
 */
 uint64_t timer_get_ms(void)
{
    return timer_now() / 1000;
}



/**
 * @brief 微秒级延时函数
 *
 * @param us 要延时的微秒数
 */
void timer_delay_us(uint32_t us)
{
    uint64_t target = timer_now() + us;
    while (timer_now() < target) {
        // 空循环，等待时间到达
    }
}

/**
 * @brief 毫秒级延时函数
 *
 * @param ms 要延时的毫秒数
 */
void timer_delay_ms(uint32_t ms)
{
    timer_delay_us(ms * 1000);
}
/*
*   @brief 回调函数
*
*@param callback 是void func_name(void)类型的函数指针
*/

void timer_register_periodic_callback(timer_periodic_callback_t callback)
{
    periodic_callback=callback;
}

/**
 * @brief TIM3中断处理函数
 */
 void TIM3_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) {
        // 清除中断标志
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);

        // 增加溢出计数
        timer_overflow_count++; //1ms溢出一次

        if (periodic_callback)      //回调函数的地址不为空，执行一次回调函数！
        periodic_callback();
    }
}
