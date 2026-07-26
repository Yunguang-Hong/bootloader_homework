#include "key.h"


void key_init(key_desc_t key)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_PuPd=GPIO_PuPd_UP;             //一定得上拉，然后选择下降沿触发中断！！
    GPIO_InitStruct.GPIO_Pin=key->pin;    //  2pin
    GPIO_Init(key->port,&GPIO_InitStruct);       //1port
}

bool key_is_pressed(key_desc_t key)
{
    return GPIO_ReadInputDataBit(key->port, key->pin) == Bit_RESET;
}

bool key_is_released(key_desc_t key)
{
    return GPIO_ReadInputDataBit(key->port, key->pin) == Bit_SET;
}
