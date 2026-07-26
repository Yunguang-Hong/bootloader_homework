
#include "stm32f4xx.h"
#include "bl_usart.h"


// USE USART3
// RX: PB11
// TX: PB10
// MODE: 8-N-1
// BAUD: 115200

bl_usart_received_func_t bl_usart_received_func=NULL;

static void bl_usart_io_init(void)
{
    GPIO_PinAFConfig(GPIOB,GPIO_PinSource10,GPIO_AF_USART3);
    GPIO_PinAFConfig(GPIOB,GPIO_PinSource11,GPIO_AF_USART3);

    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_OType=GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd=GPIO_PuPd_UP;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_100MHz;

    GPIO_InitStruct.GPIO_Pin=GPIO_Pin_10|GPIO_Pin_11;
    GPIO_Init(GPIOB,&GPIO_InitStruct);
}

static void bl_usart_lowlevel_init(void)
{
    USART_InitTypeDef USART_InitStruct;
    USART_StructInit(&USART_InitStruct);
    USART_InitStruct.USART_BaudRate=115200;
    USART_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode=USART_Mode_Rx|USART_Mode_Tx;
    USART_InitStruct.USART_Parity=USART_Parity_No;
    USART_InitStruct.USART_StopBits=USART_StopBits_1;
    USART_InitStruct.USART_WordLength=USART_WordLength_8b;
    USART_Init(USART3,&USART_InitStruct);
    USART_Cmd(USART3,ENABLE);
    // USART_DMACmd(USART3,USART_DMAReq_Tx,ENABLE);
    USART_ITConfig(USART3,USART_IT_RXNE,ENABLE);
}

static void bl_usart_it_init(void)
{
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel=USART3_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelCmd=ENABLE;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority=5;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority=0;
    NVIC_Init(&NVIC_InitStruct);
    NVIC_SetPriority(USART3_IRQn,5);
}

void bl_usart_init(void)
{
    bl_usart_lowlevel_init();
    bl_usart_it_init();
    bl_usart_io_init();
}

void bl_usart_send_bytes(uint8_t* data,size_t size)
{
    for(size_t i=0;i<size;i++)
    {
        while(USART_GetFlagStatus(USART3,USART_FLAG_TXE)==RESET);
        USART_SendData(USART3,data[i]);
    }
}

void bl_usart_received_register(bl_usart_received_func_t func)
{
    bl_usart_received_func=func;
}

void USART3_IRQHandler(void)
{
    if(USART_GetITStatus(USART3,USART_IT_RXNE)!=RESET)
    {
        if(bl_usart_received_func)
        {
            uint8_t data=USART_ReceiveData(USART3);  /*中断中使用printf时，打印的时候会一直卡在这，退不出中断，会导致单片机收不到后面的数据*/
                                                        /*使用单步调试在这下断点的时候，也只会收到一个字节，和printf的原理一样*/
                                                        /*所以最好使用异步优化调试*/
            bl_usart_received_func(&data,1);
        }
        USART_ClearITPendingBit(USART3,USART_IT_RXNE);
    }
}
