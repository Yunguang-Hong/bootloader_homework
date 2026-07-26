#ifndef __TIMER_TICK_H
#define __TIMER_TICK_H

typedef void (*timer_periodic_callback_t)(void);    //函数指针重命名，用于回调

void timer_tick_init(void);
uint64_t timer_get_us(void);
uint64_t timer_get_ms(void);
void timer_delay_us(uint32_t us);
void timer_delay_ms(uint32_t ms);
void timer_register_periodic_callback(timer_periodic_callback_t callback);  //回调函数的撰写

#endif /*__TIMER_TICK_H*/
