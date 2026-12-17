#ifndef _RTC_H
#define _RTC_H

#include "stm32f4xx.h"
#include "./lcd/bsp_lcd.h"
#include "time.h"
#include "./SYSTEM/malloc/malloc.h"

// 时钟源宏定义 LSE=32.768KHZ
#define RTC_CLOCK_SOURCE_LSE   

// 异步分频因子
#define ASYNCHPREDIV         0X7F
// 同步分频因子
#define SYNCHPREDIV          0XFF

// 时间宏定义
#define RTC_H12_AMorPM			  RTC_HOURFORMAT12_AM  
#define HOURS                     4          // 0~23
#define MINUTES                   30          // 0~59
#define SECONDS                   00          // 0~59


// 日期宏定义
#define WEEKDAY                   2         // 1~7
#define DATE                      26         // 1~31
#define MONTH                     5         // 1~12
#define YEAR                      26        // 0~99


#define ALARM_MASK                RTC_ALARMMASK_DATEWEEKDAY
#define ALARM_DATE_WEEKDAY_SEL    RTC_ALARMDATEWEEKDAYSEL_DATE
#define ALARM_DATE_WEEKDAY        1
#define RTC_Alarm_X               RTC_ALARM_A

// 时间格式宏定义
#define RTC_Format_BINorBCD  RTC_FORMAT_BIN

// 备份域寄存器宏定义            
#define RTC_BKP_DRX          RTC_BKP_DR0
// 写入到备份寄存器的数据宏定义
#define RTC_BKP_DATA         0X32F2 

extern __IO uint8_t Alarmflag;
extern RTC_HandleTypeDef Rtc_Handle;
void RTC_TimeAndDate_Set(uint8_t year,uint8_t month,uint8_t day,uint8_t weekday,
						uint8_t hours,uint8_t minutes,uint8_t seconds);
void RTC_Config(void);
void RTC_AlarmSet(uint8_t hours,uint8_t minutes,uint8_t seconds);
void timestamp_to_time(unsigned long long timestamp);

#endif
