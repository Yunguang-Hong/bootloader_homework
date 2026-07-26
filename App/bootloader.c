#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "stm32f4xx.h"
#include "console.h"
#include "bl_usart.h"
#include "ringbuff.h"
#include "crc16.h"
#include "crc32.h"
#include "timer_tick.h"
#include "stm32_flash.h"
#include "board.h"
#include "key.h"
#include "led.h"
#include "magic_header.h"
#include "utils.h"

#define BL_VERSION "0.0.1"                          /*bootloader版本*/
#define BOOTLOADER_ADDRESS 0x08000000               /*bootloader地址*/
#define APP_ADDRESS 0x08010000                      /*应用程序地址*/
#define BOOTLOADER_SIZE (48 * 1024)                 /*bootloader大小48KB*/
#define RX_RINGBUFF_SIZE (5 * 1024)                 /*环形缓冲区大小*/
#define PAYLOAD_SIZE_MAX (4096 + 8)                 /*4096是program最大数据长度，8位是program指令的地址(4)和长度(4)*/
#define PACKAGE_SIZE_MAX (4 + PAYLOAD_SIZE_MAX + 2) /*header(1)+opcode(1)+length(2)+payload+crc(2) */
#define TIMEOUT_MS 20                               /*超时时间*/
#define BOOT_DELAY 3000                             /*按键检测时间*/


// 协议常数
#define PACKAGE_HEADER_REQUEST 0xAA
#define PACKAGE_HEADER_RESPONSE 0x55

// 数据包结构常数
#define PACKAGE_HEADER_SIZE 1
#define PACKAGE_OPCODE_SIZE 1
#define PACKAGE_LENGTH_SIZE 2
#define PACKAGE_CRC_SIZE 2
#define PACKAGE_HEADER_OFFSET 0
#define PACKAGE_OPCODE_OFFSET 1
#define PACKAGE_LENGTH_OFFSET 2
#define PACKAGE_PAYLOAD_OFFSET 4
#define PACKAGE_MIN_SIZE  (PACKET_HEADER_SIZE + PACKET_OPCODE_SIZE + PACKET_LENGTH_SIZE + PACKET_CRC_SIZE)

// 参数长度常数
#define ADDR_SIZE_PARAM_LENGTH 8  // uint addr + uint size
#define ADDR_SIZE_CRC_PARAM_LENGTH 12  // uint addr + uint size + uint crc



/*为什么用枚举？
可读性：代码像文档一样清晰易懂

安全性：编译器帮助发现错误

可维护性：修改只需在一个地方进行

调试友好：调试器显示有意义的名称

团队协作：所有成员使用统一的命名规范

可扩展性：添加新状态或操作码很容易*/

typedef enum
{
    PACKAGE_STATE_HEADER,  /*等待包头*/
    PACKAGE_STATE_OPCODE,  /*等待操作码*/
    PACKAGE_STATE_LENGTH,  /*等待长度*/
    PACKAGE_STATE_PAYLOAD, /*等待数据*/
    PACKAGE_STATE_CRC16,   /*等待CRC16*/
} package_state_t;

typedef enum
{
    OPCODE_INQUIRE = 0x01, /*查询*/
    OPCODE_ERASE = 0x81,   /*擦除*/
    OPCODE_PROGRAM = 0x82, /*编写*/
    OPCODE_VERIFY = 0x83,  /*编写*/
    OPCODE_RESET = 0x21,   /*复位*/
    OPCODE_BOOT = 0x22,    /*编写*/
} opcode_t;

typedef enum
{
    OPCODE_INQUIRE_VERSION = 0x00, /*查询版本*/
    OPCODE_INQUIRE_MTU = 0x01,     /*查询MTU大小*/
} inquire_subcode_t;

typedef enum
{
    OK = 0x00,
    ERR_OPCODE = 0x01,   /*操作码错误*/
    ERR_OVERFLOW = 0x02, /*数据溢出*/
    ERR_TIMEOUT = 0x03,  /*超时*/
    ERR_FORMAT = 0x04,   /*格式错误*/
    ERR_VERIFY = 0x05,   /*验证错误*/
    ERR_PARAM = 0x06,    /*参数错误*/
    ERR_UNKNOWN = 0xFF,  /*未知错误*/
} err_code_t;

static uint8_t buff[RX_RINGBUFF_SIZE];
static ringbuff_t rxrb; /*环形缓冲区对象*/

/*数据存储格式是小端*/
static uint8_t package_buffer[PACKAGE_SIZE_MAX];             /*接收数据缓冲区*/
static size_t package_index = 0;                             /*当前接收数据的索引*/
static package_state_t package_state = PACKAGE_STATE_HEADER; /*当前状态*/
static opcode_t current_opcode;                              /*当前操作码*/
static size_t package_payload_length;                        /*数据长度*/

/**
 * @brief 验证应用程序的完整性和有效性
 * @return true-应用程序验证通过, false-应用程序验证失败
 *
 * 验证流程：
 * 1. 首先验证魔术头是否有效
 * 2. 从魔术头获取应用程序的存储信息
 * 3. 计算应用程序数据的CRC32校验值
 * 4. 与魔术头中存储的CRC32值进行比对
 */

static bool application_validate(void)
{
    /* 第一步：验证魔术头有效性 */
    if (!magic_header_validate())
    {
        printf("magic header invalid\n");
        return false; // 魔术头无效，无法验证应用程序
    }

    /* 第二步：从魔术头获取应用程序信息 */
    uint32_t addr = magic_header_get_address(); // 应用程序在Flash中的存储地址
    uint32_t size = magic_header_get_length();  // 应用程序数据长度
    uint32_t crc = magic_header_get_crc32();    // 魔术头中存储的预期CRC值

    /* 第三步：计算应用程序的实际CRC值 */
    uint32_t ccrc = crc32((uint8_t *)addr, size); // 计算实际数据的CRC32

    /* 第四步：CRC校验比对 */
    if (crc != ccrc)
    {
        printf("application crc error: expected %08X, got %08X\n", crc, ccrc);
        return false; // CRC校验失败，应用程序数据可能损坏
    }

    return true; // 所有验证通过，应用程序有效
}

static void boot_application(void)
{
    if (!application_validate())
    {
        printf("application validate failed, cannot boot\n");
        return;
    }

    printf("Booting application...\r\n");

    timer_delay_ms(2); /*等待数据发送完*/

    TIM_DeInit(TIM3);     /*为了保证bootloader的中断不干扰主程序的执行*/
    USART_DeInit(USART1); /*比如说进入到APP阶段了，APP的中断代码还没有赋能，
                          但是boot的中断信号已经产生了，就会进入到boot的中断向量表中，以至于产生Hard_fault*/
    USART_DeInit(USART3); /*所以在跳转到APP之前把bootloader的中断都关闭掉*/
    NVIC_DisableIRQ(TIM3_IRQn);
    NVIC_DisableIRQ(USART1_IRQn);
    NVIC_DisableIRQ(USART3_IRQn);

    SCB->VTOR = 0x08010000;             // 设置中断向量表偏移地址为0x08010000（前面64k留给bootloader）
    extern void JumpApp(uint32_t addr); // 跳转到应用程序
    JumpApp(APP_ADDRESS);               /*跳转到应用程序*/
}

static void bl_response(opcode_t opcode, err_code_t err_code, const uint8_t *payload, size_t payload_length)
{
    uint8_t *response = package_buffer;
    response[0] = 0x55;
    response[1] = opcode;
    response[2] = err_code;
    response[3] = (uint8_t)(payload_length & 0xFF);
    response[4] = (uint8_t)((payload_length >> 8) & 0xFF);
    if (payload_length > 0)
        memcpy(&response[5], payload, payload_length);
    uint16_t crc = crc16(response, 5 + payload_length);
    response[5 + payload_length] = (uint8_t)(crc & 0xFF);
    response[6 + payload_length] = (uint8_t)((crc >> 8) & 0xFF);

    bl_usart_send_bytes(response, 7 + payload_length);
}

// static void bl_opcode_inquire_handler_ack(opcode_t opcode,err_code_t err_code)
// {
//     bl_response(opcode,err_code,NULL,0);
// }

static void bl_opcode_inquire_handler(void)
{
    printf("inquire handler\r\n");
    if (package_payload_length != 1)
    {
        printf("inquire length error\r\n");
        return;
    }
    uint8_t subcode = get_u8(package_buffer + PACKAGE_PAYLOAD_OFFSET); /*子命令*/
    switch (subcode)
    {
    case OPCODE_INQUIRE_VERSION:
    {
        bl_response(OPCODE_INQUIRE, OK, (uint8_t *)BL_VERSION, strlen(BL_VERSION));
    }
    break;
    case OPCODE_INQUIRE_MTU:
    {
        uint8_t bmtu[2];
        put_u16(bmtu,PAYLOAD_SIZE_MAX);
        bl_response(OPCODE_INQUIRE, OK, (const uint8_t *)bmtu, sizeof(bmtu));
        break;
    }
    }
}

static void bl_opcode_erase_handler(void)
{
    printf("erase handler\r\n");
    /*安全检测1*/
    if (package_payload_length != ADDR_SIZE_PARAM_LENGTH)
    {
        printf("erase length error\r\n");
        bl_response(OPCODE_ERASE, ERR_PARAM, NULL, 0);
        return;
    }

    /*获取参数*/
    uint32_t start_address = *(uint32_t *)&package_buffer[4]; /*起始地址*/
    uint32_t size = *(uint32_t *)&package_buffer[8];          /*长度*/

    /*安全检测2,不超过flash*/
    if (start_address < FLASH_BASE_ADDRESS || start_address > FLASH_BASE_ADDRESS + FLASH_SIZE)
    {
        printf("erase start address =0x%08x,size=%uout of range\r\n", start_address, size);
        bl_response(OPCODE_ERASE, ERR_PARAM, NULL, 0);
        return;
    }

    /*安全检测3，不覆盖bootloader*/
    if (start_address < BOOTLOADER_ADDRESS + BOOTLOADER_SIZE && start_address + size > BOOTLOADER_ADDRESS)
    {
        printf("erase start address =0x%08x,size=%u overlap bootloader\r\n", start_address, size);
        bl_response(OPCODE_ERASE, ERR_PARAM, NULL, 0);
        return;
    }

    printf("erase start address =0x%08x,size=%u\r\n", start_address, size);

    stm32_flash_unlock();                          /*解锁*/
    stm32_flash_erase_sector(start_address, size); /*擦除*/
    stm32_flash_lock();                            /*上锁*/

    bl_response(OPCODE_ERASE, OK, NULL, 0);
}

static void bl_opcode_program_handler(void)
{
    printf("program handler\r\n");
    /*安全检测1*/
    if (package_payload_length <= 8)
    {
        printf("program length error\r\n");
        bl_response(OPCODE_PROGRAM, ERR_PARAM, NULL, 0);
        return;
    }

    /*获取参数*/
    uint32_t start_address = (package_buffer[7] << 24) | (package_buffer[6] << 16) | (package_buffer[5] << 8) | package_buffer[4]; /*起始地址*/
    uint32_t size = (package_buffer[11] << 24) | (package_buffer[10] << 16) | (package_buffer[9] << 8) | package_buffer[8];
    ;                                  /*长度*/
    uint8_t *data = &package_buffer[12]; /*数据*/

    /*安全检测2,不超过flash*/
    if (start_address < FLASH_BASE_ADDRESS || start_address > FLASH_BASE_ADDRESS + FLASH_SIZE)
    {
        printf("program start address =0x%08x,size=%uout of range\r\n", start_address, size);
        bl_response(OPCODE_PROGRAM, ERR_PARAM, NULL, 0);
        return;
    }

    /*安全检测3，不覆盖bootloader*/
    if (start_address < BOOTLOADER_ADDRESS + BOOTLOADER_SIZE && start_address + size > BOOTLOADER_ADDRESS)
    {
        printf("program start address =0x%08x,size=%u overlap bootloader\r\n", start_address, size);
        bl_response(OPCODE_PROGRAM, ERR_PARAM, NULL, 0);
        return;
    }
    /*安全检测4，要写入的数据是否等于payload_length-8*/
    if (size != package_payload_length - 8)
    {
        printf("program size %u does not match payload length %u\n", size, package_payload_length - 8);
        bl_response(OPCODE_PROGRAM, ERR_PARAM, NULL, 0);
        return;
    }

    printf("program start address =0x%08x,size=%u\r\n", start_address, size);

    stm32_flash_unlock();                           /*解锁*/
    stm32_flash_program(start_address, data, size); /*写入*/
    stm32_flash_lock();                             /*上锁*/

    bl_response(OPCODE_PROGRAM, OK, NULL, 0);
}

static void bl_opcode_verify_handler(void)
{
    printf("verify handler\n");

    if (package_payload_length != 12)
    {
        printf("verify packet length error: %d\n", package_payload_length);
        bl_response(OPCODE_VERIFY, ERR_PARAM, NULL, 0);
        return;
    }

    uint32_t address = (package_buffer[7] << 24) | (package_buffer[6] << 16) | (package_buffer[5] << 8) | package_buffer[4];
    uint32_t size = (package_buffer[11] << 24) | (package_buffer[10] << 16) | (package_buffer[9] << 8) | package_buffer[8];
    uint32_t crc = (package_buffer[15] << 24) | (package_buffer[14] << 16) | (package_buffer[13] << 8) | package_buffer[12];

    if (address < FLASH_BASE_ADDRESS || address + size > FLASH_BASE_ADDRESS + FLASH_SIZE)
    {
        printf("verify address=0x%08X, size=%u out of range\n", address, size);
        bl_response(OPCODE_VERIFY, ERR_PARAM, NULL, 0);
        return;
    }

    printf("verify address=0x%08X, size=%u, crc=0x%08X\n", address, size, crc);

    uint32_t ccrc = crc32((uint8_t *)address, size);

    if (ccrc != crc)
    {
        printf("verify failed: expected 0x%08X, got 0x%08X\n", crc, ccrc);
        bl_response(OPCODE_VERIFY, ERR_VERIFY, NULL, 0);
        return;
    }

    bl_response(OPCODE_VERIFY, OK, NULL, 0);
}

static void bl_opcode_reset_handler(void)
{
    printf("reset handler\r\n");
    bl_response(OPCODE_RESET, OK, NULL, 0);
    printf("System reseting...\r\n");
    timer_delay_ms(10); /*等待数据发送完*/
    NVIC_SystemReset(); /*复位*/
}

static void bl_opcode_boot_handler(void)
{
    printf("boot handler\r\n");
    bl_response(OPCODE_BOOT, OK, NULL, 0);

    boot_application(); /*跳转到应用程序*/
}

static void bl_package_handler(void)
{
    switch (current_opcode) /*处理完整包的逻辑*/
    {
    case OPCODE_INQUIRE:
    {
        bl_opcode_inquire_handler();
    }
    break;
    case OPCODE_ERASE:
    {
        bl_opcode_erase_handler();
    }
    break;
    case OPCODE_PROGRAM:
    {
        bl_opcode_program_handler();
    }
    break;
    case OPCODE_VERIFY:
    {
        bl_opcode_verify_handler();
    }
    break;
    case OPCODE_RESET:
    {
        bl_opcode_reset_handler();
    }
    case OPCODE_BOOT:
    {
        bl_opcode_boot_handler();
    }
    break;
    default:
        printf("Unknown command: %02X\n", current_opcode);
        break;
    }
}

/*状态机接收上位机数据*/
static bool bl_byte_handler(uint8_t Byte) /*处理单个字节*/
{
    bool package_complete = false; /*包接收完成标志*/
    // 超时处理
    static uint32_t last_time = 0;
    uint32_t now = timer_get_ms();
    if (now - last_time > TIMEOUT_MS) /*超时*/
    {
        if (package_state != PACKAGE_STATE_HEADER) /*不是在等待包头*/
        {
            package_index = 0;
            package_state = PACKAGE_STATE_HEADER; /*重新等待包头*/
            printf("last PACKAGE rx timeout, state=%d, index=%d\n", package_state, package_index);
        }
    }
    last_time = now;

    // 状态机处理数据
    printf("recv: %02X\n", Byte);
    package_buffer[package_index++] = Byte;
    switch (package_state)
    {
    case PACKAGE_STATE_HEADER:
        if (package_buffer[PACKAGE_HEADER_OFFSET] == PACKAGE_HEADER_REQUEST) /*包头*/
        {
            printf("header ok\n");
            package_state = PACKAGE_STATE_OPCODE;
        }
        else
        {
            package_index = PACKAGE_HEADER_OFFSET; /*重新等待包头*/
            package_state = PACKAGE_STATE_HEADER;
        }
        break;
    case PACKAGE_STATE_OPCODE:
        if (package_buffer[PACKAGE_OPCODE_OFFSET] == OPCODE_INQUIRE ||
            package_buffer[PACKAGE_OPCODE_OFFSET] == OPCODE_ERASE ||
            package_buffer[PACKAGE_OPCODE_OFFSET] == OPCODE_PROGRAM ||
            package_buffer[PACKAGE_OPCODE_OFFSET] == OPCODE_VERIFY ||
            package_buffer[PACKAGE_OPCODE_OFFSET] == OPCODE_RESET ||
            package_buffer[PACKAGE_OPCODE_OFFSET] == OPCODE_BOOT)
        {
            printf("opcode ok: %02X\n", package_buffer[PACKAGE_OPCODE_OFFSET]);
            current_opcode = (opcode_t)package_buffer[PACKAGE_OPCODE_OFFSET];
            package_state = PACKAGE_STATE_LENGTH;
        }
        else
        {
            package_index = 0; /*重新等待包头*/
            package_state = PACKAGE_STATE_HEADER;
        }
        break;
    case PACKAGE_STATE_LENGTH:
        if (package_index == PACKAGE_PAYLOAD_OFFSET)
        {
            uint16_t payload_length = get_u16(package_buffer+PACKAGE_LENGTH_OFFSET);
            if (payload_length <= PAYLOAD_SIZE_MAX)
            {
                printf("length ok: %d\n", payload_length);
                package_payload_length = payload_length;
                if (payload_length == 0)
                {
                    package_state = PACKAGE_STATE_CRC16; /*没有数据，直接接收CRC16*/
                }
                else
                {
                    package_state = PACKAGE_STATE_PAYLOAD; /*等待数据*/
                }
            }
            else
            {
                package_index = PACKAGE_HEADER_OFFSET; /*重新等待包头*/
                package_state = PACKAGE_STATE_HEADER;
            }
        }
        break;
    case PACKAGE_STATE_PAYLOAD:
        if (package_index == package_payload_length + PACKAGE_PAYLOAD_OFFSET)
        {
            package_state = PACKAGE_STATE_CRC16; /*准备接收下一个包*/
            printf("Received package: opcode=0x%02X, length=%d\r\n", current_opcode, package_payload_length);
        }
        break;
    case PACKAGE_STATE_CRC16:
    {
        if (package_index == package_payload_length + 6)
        {
            package_complete = true; /*包接收完成*/
            // 校验CRC16
            uint16_t received_crc=get_u16(package_buffer+package_payload_length+PACKAGE_PAYLOAD_OFFSET);
            uint16_t computed_crc = crc16(package_buffer, package_index - 2);                                     /*计算crc*/
            if (received_crc == computed_crc)
            {
                printf("CRC16 ok: %04X\n", received_crc);
                // 处理数据包
                for (size_t i = 4; i < package_payload_length + 4; i++)
                {
                    printf(" %02X", package_buffer[i]);
                }
                printf("\r\n");
            }
            else
            {
                printf("CRC16 error: received=0x%04X, computed=0x%04X\n", received_crc, computed_crc);
            }
            package_state = PACKAGE_STATE_HEADER; /*准备接收下一个包*/
            package_index = PACKAGE_HEADER_OFFSET;
        }
    }
    default:
        break;
    }
    return package_complete; /*返回包是否接收完成*/
}

static void bl_rx_handler(uint8_t *data, size_t size)
{
    ringbuff_puts(rxrb, data, size); /*生产者*/
}

static bool key_trap_check(void)
{
    for (uint32_t i = 0; i < BOOT_DELAY; i += 10)
    {
        if (!key_is_pressed(key0)) /*按键松开*/
        {
            return false; /*不进入bootloader模式*/
        }
        timer_delay_ms(10);
    }
    printf("key pressed for %d ms, entering bootloader...\n", BOOT_DELAY);
    return true; /*进入bootloader*/
}

static void wait_key_release(void)
{
    while (key_is_pressed(key0))
    {
        timer_delay_ms(10); /*消抖*/
    }
}

static bool press_in_check(void)
{
    if (key_is_pressed(key0))
    {
        timer_delay_ms(10); /*消抖*/
        if (key_is_pressed(key0))
        {
            return true;
        }
    }
    return false;
}

bool magic_header_trap_boot(void)
{
    if (!magic_header_validate())
    {
        printf("magic header invalid, trap into boot\n");
        return true;
    }

    if (!application_validate())
    {
        printf("application validate failed, trap into boot\n");
        return true;
    }
    return false;
}

static bool rx_trap_bool(void)
{
    for (int i = 0; i < 3000; i += 10)
    {
        timer_delay_ms(10);
        if (!ringbuff_is_empty(rxrb))
        {
            printf("received command from usart,trap into boot\n");
            return true;
        }
    }
		return false;
}

void bootloader_main(void)
{
    printf("bootloader_start\r\n");
    rxrb = ringbuff_new(buff, RX_RINGBUFF_SIZE);
    bl_usart_init();
    bl_usart_received_register(bl_rx_handler); /*注册回调*/

    key_init(key0);

    bool trapboot = false;

    if (!trapboot)
        trapboot=key_trap_check(); /*检测是否需要进入bootloader模式*/

    if (!trapboot)
        trapboot = magic_header_trap_boot(); /*检测魔术头和应用程序有效性，有误则停留在bootloader模式，不能进入到APP*/

    if (!trapboot)
        trapboot=rx_trap_bool();    /*开机(复位)3秒内是否接到数据，做升级的时候比较方便，尤其时调试的时候*/

    if (!trapboot)
    {
        printf("jump to application\r\n");
        boot_application(); /*跳转到应用程序*/
    }

    led_init(led1);
    led_on(led1);

    wait_key_release(); /*等待用户释放按键*/

    while (1)
    {
        if (press_in_check())
        {
            printf("key pressed, rebooting...\n");
            timer_delay_ms(10); /*等待数据发送完*/
            NVIC_SystemReset(); /*重启*/
        }
        if (!ringbuff_is_empty(rxrb))
        {
            uint8_t byte;
            ringbuff_get(rxrb, &byte); /*消费者*/
            if (bl_byte_handler(byte)) /*包接收完成*/
            {
                bl_package_handler(); // 这里可以添加处理完整包的逻辑
            }
        }
    }
}
