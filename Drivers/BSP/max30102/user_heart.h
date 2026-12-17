#ifndef __USER_HEART_H
#define __USER_HEART_H

#include "main.h"

void MAX30102_Data_Init(void);
void Get_MAX30102_Data(uint8_t *hr, uint8_t *spo2);

#endif
