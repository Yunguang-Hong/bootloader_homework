#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "stm32f4xx.h"
#include "board.h"

/*0x08010000->sp*/
/*0x08010004->pc*/

extern void bootloader_main(void);  //bootloaderÖ÷º¯Êý

int main()
{
    board_lowlevel_init();
    board_init();
    bootloader_main();
}
