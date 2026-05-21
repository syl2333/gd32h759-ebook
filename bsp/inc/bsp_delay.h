#ifndef __BSP_DELAY_H__
#define __BSP_DELAY_H__

#include <stdint.h>


void delay_init();
void delay_us(uint32_t us);
void delay_ms(uint32_t ms);


#endif
