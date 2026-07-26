#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "magic_header.h"
#include "crc32.h"
#include "utils.h"

#define MAGIC_HEADER_MAGIC 0x4D414749 /*"MAGI",用于快速检查*/
#define MAGIC_HEADER_ADDRESS 0x0800C000 /*魔数头地址*/

//魔数头结构体
typedef struct  /*大小使用256个字节*/
{
    uint32_t magic;     /*魔数，用于标识这是一个有效的魔数头  */
    uint32_t bitmask; /*位掩码，用于标识哪些字段有效，暂未使用*/
    uint32_t reserved1[6];   /*保留字段，供将来扩展使用*/

    uint32_t data_type; /*数据类型，标识数据的类型，比如应用程序、引导加载程序等*/
    uint32_t data_offset; /*数据偏移，数据在存储介质中的偏移地址*/
    uint32_t data_address; /*固件实际写入的地址*/
    uint32_t data_length;    /*固件大小，单位为字节*/
    uint32_t data_crc32;   /*固件的CRC32校验值，用于验证数据完整性*/
    uint32_t reserved2[11];   /*保留字段，供将来扩展使用*/

    char version[128]; /*版本字符串，描述固件的版本信息*/

    uint32_t reserved3[6]; /*保留字段，供将来扩展使用*/
    uint32_t this_address; /*魔数头自身的地址，用于自校验*/
    uint32_t this_crc32;   /*魔数头的CRC32校验值，用于验证魔数头的完整性*/
}magic_header_t;


/*检查魔数头是否合法*/
bool magic_header_validate(void)
{
    magic_header_t *header = (magic_header_t *)MAGIC_HEADER_ADDRESS;

    // 检查魔数
    if (header->magic != MAGIC_HEADER_MAGIC)
    {
        return false;
    }

    // 检查魔数头的地址
    if (header->this_address != MAGIC_HEADER_ADDRESS)
    {
        return false;
    }

    // 计算并检查魔数头的CRC32
    uint32_t computed_crc = crc32((uint8_t *)header, offset_of(magic_header_t, this_crc32));
    if (computed_crc != header->this_crc32)
    {
        return false;
    }

    // 如果需要，可以添加更多的检查

    return true; // 魔数头合法
}


magic_header_type_t magic_header_get_type(void)
{
    magic_header_t *header = (magic_header_t *)MAGIC_HEADER_ADDRESS;
    return (magic_header_type_t)header->data_type;
}

uint32_t magic_header_get_offset(void)
{
    magic_header_t *header = (magic_header_t *)MAGIC_HEADER_ADDRESS;
    return header->data_offset;
}

uint32_t magic_header_get_address(void)
{
    magic_header_t *header = (magic_header_t *)MAGIC_HEADER_ADDRESS;
    return header->data_address;
}

uint32_t magic_header_get_length(void)
{
    magic_header_t *header = (magic_header_t *)MAGIC_HEADER_ADDRESS;
    return header->data_length;
}

uint32_t magic_header_get_crc32(void)
{
    magic_header_t *header = (magic_header_t *)MAGIC_HEADER_ADDRESS;
    return header->data_crc32;
}
