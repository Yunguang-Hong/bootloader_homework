#ifndef __STM32_FLASH_H
#define __STM32_FLASH_H

#include "stm32f4xx.h"
#include <stdint.h>

#define FLASH_BASE_ADDRESS 0x08000000 /*STM32F407的FLASH起始地址*/
#define FLASH_SIZE         (512*1024) /*STM32F407的FLASH大小为1MB,只使用一般*/

void stm32_flash_unlock(void);
void stm32_flash_lock(void);
void stm32_flash_erase_sector(uint32_t addr,uint32_t size);
void stm32_flash_program(uint32_t address, uint8_t *data, uint32_t size);

#endif /*__STM32_FLASH_H*/
