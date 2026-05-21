#include "bsp_memory.h"
#include "bsp_sdram.h"

/* 内存管理表 (存放在内部 SRAM) */
static uint32_t memmapbase[MEM_ALLOC_TABLE_SIZE];

/* 内存管理设备结构体 */
struct _m_mallco_dev mallco_dev =
{
    my_mem_init,            /* init */
    my_mem_perused,         /* perused */
    (uint8_t *)SDRAM_DEVICE0_ADDR, /* membase (指向 SDRAM) */
    memmapbase,             /* memmap */
    0                       /* memready */
};

/**
 * @brief       设置内存值
 * @param       s       : 内存首地址
 * @param       c       : 要设置的值
 * @param       count   : 字节数
 * @retval      无
 */
void my_mem_set(void *s, uint8_t c, uint32_t count)
{
    uint8_t *xs = s;
    while (count--) *xs++ = c;
}

/**
 * @brief       复制内存
 * @param       des     : 目的地址
 * @param       src     : 源地址
 * @param       n       : 复制的字节数
 * @retval      无
 */
void my_mem_copy(void *des, void *src, uint32_t n)
{
    uint8_t *xdes = des;
    uint8_t *xsrc = src;
    while (n--) *xdes++ = *xsrc++;
}

/**
 * @brief       内存管理初始化
 * @param       无
 * @retval      无
 */
void my_mem_init(void)
{
    my_mem_set(mallco_dev.memmap, 0, MEM_ALLOC_TABLE_SIZE * 4); /* 管理表清零 */
    mallco_dev.memready = 1;                                     /* 内存管理就绪 */
}

/**
 * @brief       获取内存使用率
 * @param       无
 * @retval      使用率 (0~1000, 代表 0.0%~100.0%)
 */
uint16_t my_mem_perused(void)
{
    uint32_t used = 0;
    uint32_t i;

    for (i = 0; i < MEM_ALLOC_TABLE_SIZE; i++)
    {
        if (mallco_dev.memmap[i]) used++;
    }

    return (uint16_t)((used * 1000) / MEM_ALLOC_TABLE_SIZE);
}

/**
 * @brief       内存分配 (底层函数)
 * @param       size    : 要分配的内存大小 (字节)
 * @retval      内存偏移地址 (0xFFFFFFFF, 表示分配失败)
 */
static uint32_t my_mem_malloc_internal(uint32_t size)
{
    signed long i;
    uint32_t nmemb;     /* 需要的内存块数 */
    uint32_t cmemb = 0; /* 连续空内存块数 */

    if (!mallco_dev.memready) mallco_dev.init(); /* 未初始化, 先初始化 */
    if (size == 0) return 0xFFFFFFFF;            /* 分配大小为0, 直接返回 */

    nmemb = size / MEM_BLOCK_SIZE;               /* 获取需要分配的连续内存块数 */
    if (size % MEM_BLOCK_SIZE) nmemb++;

    for (i = MEM_ALLOC_TABLE_SIZE - 1; i >= 0; i--) /* 从顶层开始查找 */
    {
        if (!mallco_dev.memmap[i])
        {
            cmemb++; /* 连续空块数增加 */
        }
        else
        {
            cmemb = 0; /* 连续内存块清零 */
        }

        if (cmemb == nmemb) /* 找到了连续 nmemb 个空内存块 */
        {
            for (i = i; i < i + nmemb; i++) /* 标注内存块非空 */
            {
                mallco_dev.memmap[i] = nmemb;
            }
            return (uint32_t)i - nmemb + 1; /* 返回找到的偏移量 */
        }
    }

    return 0xFFFFFFFF; /* 未找到符合要求的内存块 */
}

/**
 * @brief       释放内存 (底层函数)
 * @param       offset  : 内存内的偏移地址
 * @retval      0, 成功; 1, 失败;
 */
static uint8_t my_mem_free_internal(uint32_t offset)
{
    uint32_t i;

    if (!mallco_dev.memready)
    {
        mallco_dev.init();
        return 1;
    }

    if (offset < MEM_ALLOC_TABLE_SIZE) /* 偏移在内存池内 */
    {
        uint32_t nmemb = mallco_dev.memmap[offset]; /* 占用块数 */

        for (i = 0; i < nmemb; i++) /* 内存块清零 */
        {
            mallco_dev.memmap[offset + i] = 0;
        }

        return 0;
    }
    else
    {
        return 2; /* 偏移超区 */
    }
}

/**
 * @brief       释放内存 (用户接口)
 * @param       ptr     : 内存首地址
 * @retval      无
 */
void my_mem_free(void *ptr)
{
    uint32_t addr;

    if (ptr == NULL) return; /* 地址为空 */

    addr = (uint32_t)ptr;

    if (addr < (uint32_t)mallco_dev.membase || addr >= ((uint32_t)mallco_dev.membase + MEM_MAX_SIZE))
    {
        return; /* 地址不在管理范围内 */
    }

    my_mem_free_internal((addr - (uint32_t)mallco_dev.membase) / MEM_BLOCK_SIZE); /* 释放 */
}

/**
 * @brief       内存分配 (用户接口)
 * @param       size    : 要分配的内存大小 (字节)
 * @retval      分配到的内存首地址 (NULL, 表示分配失败)
 */
void *my_mem_malloc(uint32_t size)
{
    uint32_t offset;

    offset = my_mem_malloc_internal(size);

    if (offset == 0xFFFFFFFF)
    {
        return NULL;
    }
    else
    {
        return (void *)((uint32_t)mallco_dev.membase + offset * MEM_BLOCK_SIZE);
    }
}

/**
 * @brief       重新分配内存 (用户接口)
 * @param       ptr     : 旧内存首地址
 * @param       size    : 要分配的内存大小 (字节)
 * @retval      新分配到的内存首地址 (NULL, 表示分配失败)
 */
void *my_mem_realloc(void *ptr, uint32_t size)
{
    uint32_t offset;

    offset = my_mem_malloc_internal(size);

    if (offset == 0xFFFFFFFF)
    {
        return NULL;
    }
    else
    {
        my_mem_copy((void *)((uint32_t)mallco_dev.membase + offset * MEM_BLOCK_SIZE), ptr, size); /* 复制旧内存内容 */
        my_mem_free(ptr);                                                                          /* 释放旧内存 */
        return (void *)((uint32_t)mallco_dev.membase + offset * MEM_BLOCK_SIZE);                   /* 返回新地址 */
    }
}
