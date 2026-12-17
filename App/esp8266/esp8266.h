#ifndef _ESP8266_H
#define _ESP8266_H

#include "./SYSTEM/usart/usart.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

uint8_t ESP8266_Init(void);
void GET_Time(uint64_t *time);
void GET_Weather(uint8_t *code,uint8_t *temperature);
void DIS_Wifi(void);

#endif 
