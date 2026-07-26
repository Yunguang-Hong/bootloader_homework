#ifndef __MAGIC_HEADER_H
#define __MAGIC_HEADER_H
#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    MAGIC_HEADER_TYPE_APP=0x00,
    // 未来可以在这里添加新类型，不影响现有代码,枚举的好处
}magic_header_type_t;


bool magic_header_validate(void);
magic_header_type_t magic_header_get_type(void);
uint32_t magic_header_get_offset(void);
uint32_t magic_header_get_address(void);
uint32_t magic_header_get_length(void);
uint32_t magic_header_get_crc32(void);

#endif/*__MAGIC_HEADER_H*/

/*新固件文件--keil生成
    ↓
[魔术头生成工具] → 添加元数据   --python脚本
    ↓
带魔术头的升级文件
    ↓
[Bootloader] → 读取魔术头 → 验证 → 烧录 → 跳转
    ↓
运行新固件*/
