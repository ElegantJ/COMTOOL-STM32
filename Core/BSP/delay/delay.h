
#ifndef __DELAY_H
#define __DELAY_H

#include "main.h"

#define OS_USED  1  /* Use the FreeRTOS-aware delay implementation. */

void delay_init(uint16_t sysclk);
void delay_ms(uint16_t nms);
void delay_us(uint32_t nus);


#endif
