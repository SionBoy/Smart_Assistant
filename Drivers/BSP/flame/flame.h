#ifndef _FLAME_H
#define _FLAME_H

#include "stm32f4xx.h"

// 使用 PC2 作为火焰传感器的数字输入引脚
#define FLAME_DO_PORT               GPIOE
#define FLAME_DO_PIN                GPIO_PIN_3
#define FLAME_DO_CLK_ENABLE()       __GPIOE_CLK_ENABLE()

// 火焰触发逻辑（根据常见模块：有火焰时 DO 输出低电平）
#define FLAME_ACTIVE_LEVEL          GPIO_PIN_RESET
#define FLAME_INACTIVE_LEVEL        GPIO_PIN_SET

// 对外接口
void FLAME_DO_Init(void);           // 初始化 GPIO
uint8_t FLAME_IsDetected(void);     // 返回 1=有火，0=无火
    


void FLAME_DO_Init(void);
uint8_t FLAME_IsDetected(void);
//float MQ135_GetData_PPM(void);

#endif
