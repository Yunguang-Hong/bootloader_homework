#ifndef __LED_H_
#define __LED_H_
#include <stdint.h>
#include <stdbool.h>
#include "stm32f4xx.h"

struct led_desc
{
    GPIO_TypeDef * port;
    uint16_t pin;
    BitAction on_lvl;
    BitAction off_lvl;
};

typedef struct led_desc * led_desc_t;   //重命名结构体指针

void led_init(led_desc_t led);
void led_set(led_desc_t led ,bool onoff);
void led_on(led_desc_t led);
void led_off(led_desc_t led);

#endif /*__LED_H_*/
