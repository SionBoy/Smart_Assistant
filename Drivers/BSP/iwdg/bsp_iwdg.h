#ifndef _BSP_IWDG_H
#define _BSP_IWDG_H

#include "stm32f4xx_hal.h"

void IWDG_Config(uint8_t prv ,uint16_t rlv);
void IWDG_Feed(void);

#endif
