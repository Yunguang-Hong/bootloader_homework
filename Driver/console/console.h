#ifndef __CONSOLE_H_
#define __CONSOLE_H_
#include <stdint.h>


typedef void (*usart_received_func_t)(uint8_t data);

void console_init(void);
void usart_send(uint8_t data);
void usart_received_register(usart_received_func_t func);


#endif /*__CONSOLE_H_*/
