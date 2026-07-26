#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "board.h"
#include "stm32f4xx.h"
#include "console.h"
#include "bl_usart.h"
#include "timer_tick.h"
#include "key.h"
#include "led.h"

void board_lowlevel_init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD,ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE,ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1,ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2,ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);   /*用于打印日志*/
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3,ENABLE);   /*用于与上位机通信*/
    // RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG,ENABLE);   //EXTI需要开这个
}


//创建结构体变量,对三个灯进行描述
static struct led_desc _led0={GPIOE,GPIO_Pin_5,Bit_RESET,Bit_SET};
static struct led_desc _led1={GPIOE,GPIO_Pin_6,Bit_RESET,Bit_SET};
static struct led_desc _led2={GPIOC,GPIO_Pin_13,Bit_RESET,Bit_SET};

//创建结构体指针常量，ledx不能变
led_desc_t led0=&_led0;
led_desc_t led1=&_led1;
led_desc_t led2=&_led2;


//PE0,PE1
static struct key_desc _key0={GPIOE,GPIO_Pin_1};
static struct key_desc _key1={GPIOE,GPIO_Pin_0};

 key_desc_t key0=&_key0;
 key_desc_t key1=&_key1;

// static void led_key_init(void)
// {
//     led_init(led0);
//     led_init(led1);
//     led_init(led2);

//     key_init(key0);
//     key_init(key1);
// }


void board_init(void)
{
//    led_key_init();
    console_init();
    bl_usart_init();
    timer_tick_init();
}
