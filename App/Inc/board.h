#ifndef __BOARD_H
#define __BOARD_H
#include "stm32f4xx.h"
#include "led.h"
#include "key.h"


void board_lowlevel_init(void);
void board_init(void);

extern led_desc_t led1;
extern led_desc_t led2;
extern led_desc_t led3;

extern key_desc_t key0;
extern key_desc_t key1;
#endif/*__BOARD_H*/



