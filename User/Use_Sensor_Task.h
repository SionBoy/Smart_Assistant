#ifndef  _USE_SENSOR_TASK_H
#define  _USE_SENSOR_TASK_H

#include "main.h"
#include "Use_Task.h"
#include "./rtc/rtc.h"
#include "./max30102/user_heart.h"
#include "./dht11/dht11.h" 
#include "./esp8266/esp8266.h"
#include "./mpu6050/mpu6050.h"
#include "inv_mpu.h"
#include "inv_mpu_dmp_motion_driver.h"

typedef struct {
	RTC_TimeTypeDef rtc_time;
	RTC_DateTypeDef rtc_date;
    DHT11_Data_TypeDef dht11_data;
	uint8_t Hr_Data;
	uint8_t Spo2_Data;
	uint8_t flame_flag;
	uint16_t env_value;
	uint32_t Step_Data;
	MPU6050_Data_TypeDef mpu6050_data
	
} SensorData_t;

extern SensorData_t sens_data;
extern SensorData_t r_sens_queue;

void Sensor_Data_task(void const * argument);
void esp8266_task(void const * argument);

#endif
