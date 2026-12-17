#include "./mq-135/mq135.h"
#include "./mq-135/bsp_adc.h"
#include "./SYSTEM/delay/delay.h"
#include "math.h"

uint16_t MQ135_GetData(void)
{
	uint32_t  tempData = 0;
	for(uint8_t i=0; i< MQ135_SAMPLES; i++)
	{
		/*    累加    */
		tempData += ADC_ConvertedValue[0];
		delay_ms(5);
	}
	
	tempData/= MQ135_SAMPLES;
	return  tempData*100/4096;
}


