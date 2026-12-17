#ifndef _MQ135_H
#define _MQ135_H

#include "stm32f4xx.h"


 //采样次数
#define MQ135_SAMPLES         10

uint16_t MQ135_GetData(void);
//float MQ135_GetData_PPM(void);

#endif
