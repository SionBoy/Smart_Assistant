#include "./rtc/rtc.h"

RTC_HandleTypeDef Rtc_Handle;

__IO uint8_t Alarmflag =0;
void RTC_TimeAndDate_Set(uint8_t year,uint8_t month,uint8_t day,uint8_t weekday,
						 uint8_t hours,uint8_t minutes,uint8_t seconds)
{
	RTC_DateTypeDef  RTC_DateStructure;
    RTC_TimeTypeDef  RTC_TimeStructure;
	// 初始化时间
	RTC_TimeStructure.TimeFormat = RTC_H12_AMorPM;
	RTC_TimeStructure.Hours = hours;        
	RTC_TimeStructure.Minutes = minutes;      
	RTC_TimeStructure.Seconds = seconds;      
    HAL_RTC_SetTime(&Rtc_Handle,&RTC_TimeStructure, RTC_FORMAT_BIN);
    // 初始化日期	
	RTC_DateStructure.WeekDay = weekday;       
	RTC_DateStructure.Date = day;         
	RTC_DateStructure.Month = month;         
	RTC_DateStructure.Year = year;        
    HAL_RTC_SetDate(&Rtc_Handle,&RTC_DateStructure, RTC_FORMAT_BIN);
    
    HAL_RTCEx_BKUPWrite(&Rtc_Handle,RTC_BKP_DRX, RTC_BKP_DATA);
}
/**
  * @brief  RTC配置：选择RTC时钟源，设置RTC_CLK的分频系数
  * @param  无
  * @retval 无
  */
void RTC_CLK_Config(void)
{  
	RCC_OscInitTypeDef        RCC_OscInitStruct;
	RCC_PeriphCLKInitTypeDef  PeriphClkInitStruct;

	// 配置RTC外设
	Rtc_Handle.Instance = RTC;

	/*使能 PWR 时钟*/
	__HAL_RCC_PWR_CLK_ENABLE();
	/* PWR_CR:DBF置1，使能RTC、RTC备份寄存器和备份SRAM的访问 */
	HAL_PWR_EnableBkUpAccess();

	#if defined (RTC_CLOCK_SOURCE_LSE)
	/* 初始化LSE */ 
	RCC_OscInitStruct.OscillatorType =  RCC_OSCILLATORTYPE_LSI | RCC_OSCILLATORTYPE_LSE;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
	RCC_OscInitStruct.LSEState = RCC_LSE_ON;
	RCC_OscInitStruct.LSIState = RCC_LSI_OFF;
	HAL_RCC_OscConfig(&RCC_OscInitStruct);
	/* 选择LSE做为RTC的时钟源 */
	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_RTC;
	PeriphClkInitStruct.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
	HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct);

//	/* Configures the External Low Speed oscillator (LSE) drive capability */
//	__HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_HIGH);  

	#endif /* RTC_CLOCK_SOURCE_LSI */

	/* 使能RTC时钟 */
	__HAL_RCC_RTC_ENABLE(); 


	/*=====================初始化同步/异步预分频器的值======================*/
	/* 驱动日历的时钟ck_spare = LSE/[(255+1)*(127+1)] = 1HZ */

	/* 设置异步预分频器的值 */
	Rtc_Handle.Init.AsynchPrediv = ASYNCHPREDIV;
	/* 设置同步预分频器的值 */
	Rtc_Handle.Init.SynchPrediv  = SYNCHPREDIV;	
	Rtc_Handle.Init.HourFormat   = RTC_HOURFORMAT_24; 
	
	HAL_RTC_Init(&Rtc_Handle);	
	/* 等待 RTC APB 寄存器同步 */
	HAL_RTC_WaitForSynchro(&Rtc_Handle);
}

void RTC_Config(void)
{
	/* RTC配置：选择时钟源，设置RTC_CLK的分频系数 */
	RTC_CLK_Config();

	if (HAL_RTCEx_BKUPRead(&Rtc_Handle,RTC_BKP_DRX) !=0X32F3)
	{				
		/* 设置时间和日期 */
		RTC_TimeAndDate_Set(YEAR,MONTH,DATE,WEEKDAY,HOURS,MINUTES,SECONDS);
	}
	else
	{
		/* 检查是否电源复位 */
		if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST) != RESET)
		{
//		  printf("\r\n 发生电源复位....\r\n");
		}
		/* 检查是否外部复位 */
		else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST) != RESET)
		{
//		  printf("\r\n 发生外部复位....\r\n");
		}
//		printf("\r\n 不需要重新配置RTC....\r\n");    
		/* 使能 PWR 时钟 */
		__HAL_RCC_PWR_CLK_ENABLE();
		/* PWR_CR:DBF置1，使能RTC、RTC备份寄存器和备份SRAM的访问 */
		HAL_PWR_EnableBkUpAccess();
		/* 等待 RTC APB 寄存器同步 */
		HAL_RTC_WaitForSynchro(&Rtc_Handle);
	} 
}

//时间戳转时间
void timestamp_to_time(unsigned long long timestamp)
{
	time_t t = (time_t)(timestamp/1000);
	t += 8 * 3600;
	struct tm *stm= localtime(&t);	
	RTC_TimeAndDate_Set(stm->tm_year-100,stm->tm_mon+1,stm->tm_mday,
						(stm->tm_wday == 0) ? 7 : stm->tm_wday,stm->tm_hour,stm->tm_min,stm->tm_sec);
}
void RTC_AlarmSet(uint8_t hours,uint8_t minutes,uint8_t seconds)
{
    RTC_AlarmTypeDef  RTC_AlarmStructure;
    /* 设置闹钟时间 */
    RTC_AlarmStructure.Alarm = RTC_Alarm_X;
    RTC_AlarmStructure.AlarmTime.TimeFormat     = RTC_H12_AMorPM;
    RTC_AlarmStructure.AlarmTime.Hours   = hours;
    RTC_AlarmStructure.AlarmTime.Minutes = minutes;
    RTC_AlarmStructure.AlarmTime.Seconds = seconds;
    RTC_AlarmStructure.AlarmMask = ALARM_MASK;
    RTC_AlarmStructure.AlarmDateWeekDaySel = ALARM_DATE_WEEKDAY_SEL;
    RTC_AlarmStructure.AlarmDateWeekDay = ALARM_DATE_WEEKDAY;  

    HAL_RTC_SetAlarm_IT(&Rtc_Handle,&RTC_AlarmStructure, RTC_Format_BINorBCD); 
  
    /* RTC 闹钟中断配置 */
    HAL_NVIC_SetPriority(RTC_Alarm_IRQn, 0, 0);
    /* 使能RTC闹钟中断 */
    HAL_NVIC_EnableIRQ(RTC_Alarm_IRQn);
} 

void HAL_RTC_AlarmAEventCallback(RTC_HandleTypeDef *hrtc)
{
	/* 闹钟时间到，蜂鸣器标志位置1 */
	Alarmflag = 1;
}

/**
  * @brief  RTC闹钟中断服务函数
  * @param  None
  * @retval None
  */
void RTC_Alarm_IRQHandler(void)
{
  HAL_RTC_AlarmIRQHandler(&Rtc_Handle);
}

