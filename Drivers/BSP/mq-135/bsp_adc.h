#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "stm32f4xx.h"

//  MQ135
#define RHEOSTAT_NOFCHANEL          1

// ADC 及 GPIO 宏定义（PC3 = MQ135）
#define RHEOSTAT_ADC_GPIO_PORT      GPIOC
#define RHEOSTAT_ADC_GPIO_PIN       GPIO_PIN_3
#define RHEOSTAT_ADC_GPIO_CLK_ENABLE()   __GPIOC_CLK_ENABLE()
#define RHEOSTAT_ADC_CHANNEL        ADC_CHANNEL_13

// ADC1 及 DMA 配置
#define RHEOSTAT_ADC                ADC1
#define RHEOSTAT_ADC_CLK_ENABLE()   __ADC1_CLK_ENABLE()
#define RHEOSTAT_ADC_DR_ADDR        (uint32_t)(&ADC1->DR)

#define RHEOSTAT_ADC_DMA_CLK_ENABLE()   __HAL_RCC_DMA2_CLK_ENABLE()
#define RHEOSTAT_ADC_DMA_STREAM     DMA2_Stream0
#define RHEOSTAT_ADC_DMA_CHANNEL    DMA_CHANNEL_0

// 转换结果数组（单元素）
extern __IO uint16_t ADC_ConvertedValue[RHEOSTAT_NOFCHANEL];

// 初始化函数
void ADCx_Init(void);

#endif



