#include <stdint.h>
#include <stdbool.h>

#include "led.h"


void led_init(led_desc_t led)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_Pin = led->pin;
    GPIO_Init(led->port, &GPIO_InitStruct);

    GPIO_WriteBit(led->port, led->pin, led->off_lvl);
}


void led_set(led_desc_t led ,bool onoff)
{
    GPIO_WriteBit(led->port,led->pin,onoff?led->on_lvl:led->off_lvl);
}

void led_on(led_desc_t led)
{
    GPIO_WriteBit(led->port,led->pin,led->on_lvl);
}

void led_off(led_desc_t led)
{
    GPIO_WriteBit(led->port,led->pin,led->off_lvl);
}
