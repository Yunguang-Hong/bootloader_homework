#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "ringbuff.h"


struct ringbuff
{
    uint16_t head; /*写索引*/
    uint16_t tail; /*读索引*/
    uint16_t size; /*缓冲区大小*/

    uint8_t buffer[];   /*柔性数组*/
};


ringbuff_t ringbuff_new(uint8_t* buff,uint16_t length)
{
    ringbuff_t rb=(ringbuff_t)buff; //创建环形缓冲区对象

    rb->head=0;
    rb->tail=0;
    rb->size=length-sizeof(struct ringbuff); /*减去结构体的大小，得到实际缓冲区大小*/
    return rb;
}

static inline uint16_t next_head(ringbuff_t rb)
{
    return rb->head+1==rb->size?0:rb->head+1; /*环形缓冲区*/
}

static inline uint16_t next_tail(ringbuff_t rb)
{
    return rb->tail+1==rb->size?0:rb->tail+1; /*环形缓冲区*/
}

bool ringbuff_is_empty(ringbuff_t rb)
{
    return rb->head==rb->tail;
}

bool ringbuff_is_full(ringbuff_t rb)
{
    return next_head(rb)==rb->tail;
}


bool ringbuff_put(ringbuff_t rb,uint8_t data)
{
    if(!ringbuff_is_full(rb))
    {
        rb->buffer[rb->head]=data;
        rb->head=next_head(rb);
        return true;
    }
    return false;
}

bool ringbuff_get(ringbuff_t rb,uint8_t* data)
{
    if(!ringbuff_is_empty(rb))
    {
        *data=rb->buffer[rb->tail];
        rb->tail=next_tail(rb);
        return true;
    }
    return false;
}

bool ringbuff_puts(ringbuff_t rb,uint8_t* data,size_t size)
{
    for(size_t i=0;i<size;i++)
    {
        if(!ringbuff_put(rb,data[i]))
        {
            return false;   /*放不下了*/
        }
    }
    return true;
}

uint32_t ringbuff_gets(ringbuff_t rb, uint8_t *data, uint32_t length)
{
    uint32_t count = 0;
    while (length--)
    {
        if (!ringbuff_get(rb, data++))
            break;
        count++;
    }
    return count;
}
