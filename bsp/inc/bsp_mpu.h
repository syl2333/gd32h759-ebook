#ifndef __BSP_MPU_H__
#define __BSP_MPU_H__
#include <stdint.h>


void mpu_set_protection(uint32_t baseaddr, uint32_t size, uint32_t rnum, uint8_t de, uint8_t ap, uint8_t sen, uint8_t cen, uint8_t ben);   /* 设置某个区域的MPU保护 */
void mpu_config(void);   /* 设置需要保护的存储块 */


#endif
