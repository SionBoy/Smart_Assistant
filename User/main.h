#ifndef __MAIN_H
#define __MAIN_H

#include "stm32f4xx_hal.h"
#include <stdio.h>
#include <stdarg.h>

#include "Use_Task.h"


#include "./touch/gt9xx.h"
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./SYSTEM/malloc/malloc.h"

//BSP
#include "./max30102/user_heart.h"
#include "./max30102/max30102.h"
#include "./dht11/dht11.h"
#include "./mq-135/mq135.h"
#include "./mq-135/bsp_adc.h"
#include "./flame/flame.h"
#include ".\key\bsp_key.h"

#include "./BSP/NORFLASH/norflash.h"
#include "./esp8266/esp8266.h"

#endif
