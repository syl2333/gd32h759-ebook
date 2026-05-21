#ifndef __BSP_SDRAM_H__
#define __BSP_SDRAM_H__
#include <stdint.h>


#define SDRAM_DEVICE0_ADDR         ((uint32_t)(0XC0000000))           /* SDRAM开始地址 */
#define SDRAM_DEVICE0_END          ((uint32_t)(SDRAM_DEVICE0_ADDR + (32 * 1024 * 1024)))

#define SDRAM_TEST_SIZE   32 * 1024        // 测试的字节数
#define SDRAM_TEST_ADDR   0x00000000  // 测试在 SDRAM 中的物理偏移地址

void sdram_init(uint32_t sdram_device);                               /* SDRAM 初始化 */
void sdram_writebuffer_8(uint8_t *pbuf, uint32_t addr, uint32_t n);   /* SDRAM 写入 */
void sdram_readbuffer_8(uint8_t *pbuf, uint32_t addr, uint32_t n);    /* SDRAM 读取 */
void sdram_haardware_test(void);
#endif
