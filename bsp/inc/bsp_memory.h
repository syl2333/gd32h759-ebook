#ifndef __BSP_MEMORY_H__
#define __BSP_MEMORY_H__

#include "gd32h7xx.h"
#include <stdint.h>
#include <stdlib.h>

/* 内存池定义 */
#define MEM_BLOCK_SIZE      1024                             /* 内存块大小为 1KB */
#define MEM_MAX_SIZE        (32 * 1024 * 1024)               /* 管理的 SDRAM 总大小: 32MB */
#define MEM_ALLOC_TABLE_SIZE (MEM_MAX_SIZE / MEM_BLOCK_SIZE) /* 管理表大小 */

/* 内存管理结构体 */
struct _m_mallco_dev
{
    void (*init)(void);            /* 初始化 */
    uint16_t (*perused)(void);     /* 内存使用率 */
    uint8_t *membase;              /* 内存池管理基地址 */
    uint32_t *memmap;              /* 内存管理状态表 */
    uint8_t memready;              /* 内存管理就绪标志 */
};

extern struct _m_mallco_dev mallco_dev; /* 在 bsp_memory.c 里面定义 */

/* 用户接口 */
void my_mem_init(void);                             /* 初始化 */
void *my_mem_malloc(uint32_t size);                 /* 内存分配 */
void *my_mem_realloc(void *ptr, uint32_t size);     /* 内存重新分配 */
void my_mem_free(void *ptr);                        /* 内存释放 */
uint16_t my_mem_perused(void);                      /* 内存使用率 */

/* 底层接口 */
void my_mem_set(void *s, uint8_t c, uint32_t count);    /* 设置内存值 */
void my_mem_copy(void *des, void *src, uint32_t n);     /* 复制内存 */

#endif
