#include "main.h"
#include "./BSP/SDIO/sdio_sdcard.h"
#include "Use_Sensor_Task.h"
#include "./wm8978/wm8978.h"
#include "./wm8978/mp3Player.h"
#include "./led/bsp_led.h"  
#include "./mpu6050/mpu6050.h"
#include "inv_mpu.h"
#include "inv_mpu_dmp_motion_driver.h"
/**
	**************************************************************
	* Description : 初始化WiFi模块使能引脚，并禁用WiFi模块
	* Argument(s) : none.
	* Return(s)   : none.
	**************************************************************
	*/
static void WIFI_PDN_INIT(void)
{
	/*定义一个GPIO_InitTypeDef类型的结构体*/
	GPIO_InitTypeDef GPIO_InitStruct;
	/*使能引脚时钟*/	
	__HAL_RCC_GPIOB_CLK_ENABLE();
	/*选择要控制的GPIO引脚*/															   
	GPIO_InitStruct.Pin = GPIO_PIN_13;	
	/*设置引脚的输出类型为推挽输出*/
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;      
	/*设置引脚为上拉模式*/
	GPIO_InitStruct.Pull  = GPIO_PULLUP;
	/*设置引脚速率为高速 */   
	GPIO_InitStruct.Speed = GPIO_SPEED_FAST; 
	/*调用库函数，使用上面配置的GPIO_InitStructure初始化GPIO*/
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);	
	/*禁用WiFi模块*/
	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_13,GPIO_PIN_RESET);  
}

static void Hard_Init(void)
{
	HAL_Init();
	/*禁用WiFi模块*/
	WIFI_PDN_INIT();
    sys_stm32_clock_init(360, 25, 2, 8);    /* 设置时钟,180Mhz */
    delay_init(180);                        /* 延时初始化 */
    DEBUG_USART_Config();                     /* 初始化USART */
//	norflash_init();
	SDRAM_Init();							/*外部sdram初始化*/
	my_mem_init(SRAMIN);                                 /* 初始化内部内存池 */
//    my_mem_init(SRAMEX);                                 /* 初始化外部内存池 */
//    my_mem_init(SRAMCCM);                                /* 初始化CCM内存池 */
	
/*********************************************************************************/
/*********************************************************************************/
	lv_init();                               /* lvgl系统初始化 */
    lv_port_disp_init();                     /* lvgl显示接口初始化,放在lv_init()的后面 */
    lv_port_indev_init();
	BEEP_GPIO_Config();
	LED_GPIO_Config();
	RTC_Config();
	Key_GPIO_Config();
	
//		wm8978_Init();

	MAX30102_Init();
	MAX30102_Data_Init();
	dht11_init();
	MPU6050_Init();
	mpu_dmp_init();
	
	ADCx_Init();  //mq135
	FLAME_DO_Init();
}


int main(void)                                                                                                                                                                  
{
	Hard_Init();

	FreeRTOS_Task_Init();
	
	while(1)
	{

	}

}
 
