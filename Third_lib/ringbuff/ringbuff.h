#ifndef    __RINGBUFF_H__
#define    __RINGBUFF_H__



struct ringbuff;
typedef struct ringbuff* ringbuff_t;

ringbuff_t ringbuff_new(uint8_t* buff,uint16_t length);
bool ringbuff_is_empty(ringbuff_t rb);
bool ringbuff_is_full(ringbuff_t rb);
bool ringbuff_put(ringbuff_t rb,uint8_t data);
bool ringbuff_get(ringbuff_t rb,uint8_t* data);
bool ringbuff_puts(ringbuff_t rb, uint8_t* data,size_t size);
uint32_t ringbuff_gets(ringbuff_t rb,uint8_t* data,size_t size);


#endif /* __RINGBUFF_H__  */
