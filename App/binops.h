#ifndef __BITOPS_H__
#define __BITOPS_H__

/*
 * bitops.h - 二进制数据操作工具集
 *
 * 功能：提供一套高效的内存读写函数，支持多种基本数据类型
 * 注意事项：
 *   - 参数ptr必须允许非对齐内存访问
 *   - 数据格式：小端格式（Little Endian）
 *   - 单片机必须是小端格式
 */

#include <stdint.h>
#include <string.h>
#include <stddef.h>

/* 定义模板宏：从内存读取指定类型数据 */
//const void* 表示只读指针所指向的数据
#define __GET_VALUE_TEMPATE(_name, _type) \
static inline _type get_##_name(const void *ptr) { \
    return *(_type*)ptr;\
}

/* 定义模板宏：读取数据并递增指针 */
#define __GET_VALUE_INC_TEMPATE(_name,_type)\
static inline _type get_##_name##_inc( void  **ptr){\
   const uint8_t *p=*(uint8_t**)ptr;\
    *(uint8_t**)ptr+=sizeof(_type);\
    return get_##_name(p);\
}


/* 定义模板宏：向内存写入指定类型数据 */
#define __PUT_VALUE_TEMPATE(_name, _type) \
static inline void put_##_name(void* ptr,_type data){\
    *(_type*)ptr=data;\
}

/* 定义模板宏：写入数据并递增指针 */
#define __PUT_VALUE_INC_TEMPATE(_name,_type)\
static inline void put_##_name##_inc(void **ptr,_type data){\
    uint8_t *p=*(uint8_t**)ptr;\
    *(uint8_t**)ptr+=sizeof(_type);\
    put_##_name(p,data);\
}


/*
 * 宏工厂模板：批量生成多种数据类型的操作函数
 * 参数：_micro - 需要批量生成的宏模板
 */
#define __VALUE_OPERATION_TEMPATE(_micro)\
_micro(i8,int8_t)\
_micro(u8,uint8_t)\
_micro(i16,int16_t)\
_micro(u16,uint16_t)\
_micro(i32,int32_t)\
_micro(u32,uint32_t)\
_micro(i64,int64_t)\
_micro(u64,uint64_t)\
_micro(float,float)\
_micro(double,double)

// 批量生成基础读取函数（如：get_i8, get_u8, ...）
__VALUE_OPERATION_TEMPATE(__GET_VALUE_TEMPATE)
// 批量生成带递增的读取函数（如：get_i8_inc, get_u8_inc, ...）
__VALUE_OPERATION_TEMPATE(__GET_VALUE_INC_TEMPATE)
// 批量生成基础写入函数（如：put_i8, put_u8, ...）
__VALUE_OPERATION_TEMPATE(__PUT_VALUE_TEMPATE)
// 批量生成带递增的写入函数（如：put_i8_inc, put_u8_inc, ...）
__VALUE_OPERATION_TEMPATE(__PUT_VALUE_INC_TEMPATE)

/*
 * 从内存复制指定长度的字节数据
 * @param ptr   源内存地址
 * @param data  目标缓冲区
 * @param length 要复制的字节数
 */
static inline void get_bytes(const uint8_t* ptr,uint8_t* data,uint32_t length)
{
    memcpy(data,ptr,length);
}

/*
 * 从内存复制指定长度的字节数据并递增指针
 * @param ptr   指向源指针的指针（二级指针）
 * @param data  目标缓冲区
 * @param length 要复制的字节数
 */
static inline void get_bytes_inc( uint8_t** ptr,uint8_t* data,uint32_t length)
{
    memcpy(data,*ptr,length);
    *ptr+=length;
}

/*
 * 向内存写入指定长度的字节数据
 * @param ptr    目标内存地址
 * @param data   源数据缓冲区
 * @param length 要写入的字节数
 */
static inline void put_bytes(uint8_t* ptr,const uint8_t* data,uint32_t length)
{
    if(data==NULL||length==0)
        return;

    memcpy(ptr,data,length);
}


/*
 * 向内存写入指定长度的字节数据并递增指针
 * @param ptr    指向目标指针的指针（二级指针）
 * @param data   源数据缓冲区
 * @param length 要写入的字节数
 */

static inline void put_bytes_inc(uint8_t **ptr,const uint8_t* data,uint32_t length)
{
    if(data==NULL||length==0)
       return;

    memcpy(*ptr,data,length);

    *ptr+=length;
}


#endif /* __BITOPS_H__ */
