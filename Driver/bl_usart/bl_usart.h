#ifndef __BL_USART_H__
#define __BL_USART_H__
#include <stdint.h>
#include <stddef.h>

typedef void (*bl_usart_received_func_t)(uint8_t *data,size_t size);/*为了兼容DMA，数据个数和数组指针*/
void bl_usart_init(void);
void bl_usart_send_bytes(uint8_t* data,size_t size);
void bl_usart_received_register(bl_usart_received_func_t func);



#endif /*__BL_USART_H__*/
