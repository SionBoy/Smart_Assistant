#include "Use_Sensor_Task.h"
#include ".\key\bsp_key.h" 

SensorData_t sens_data;
SensorData_t r_sens_queue;
uint8_t  max30102_flag=0;
extern uint8_t env_flag;
void Sensor_Data_task(void const * argument)
{	
	for(;;)
	{		
		if(lv_scr_act()==guider_ui.screen)
		{
			HAL_RTC_GetTime(&Rtc_Handle, &sens_data.rtc_time, RTC_FORMAT_BIN);
			HAL_RTC_GetDate(&Rtc_Handle, &sens_data.rtc_date, RTC_FORMAT_BIN);
		
			if (Key_Scan(KEY1_GPIO_PORT,KEY1_PIN) == KEY_ON )
			{		
				if(max30102_flag==1)max30102_flag=0;
				else max30102_flag=1;
			} 

			if(max30102_flag)
			{
				Get_MAX30102_Data(&sens_data.Hr_Data, &sens_data.Spo2_Data);
			}
			else
			{
				mpu_dmp_get_data(&sens_data.mpu6050_data.pitch,&sens_data.mpu6050_data.roll,&sens_data.mpu6050_data.yaw);
			}
			
			dht11_read_data(&sens_data.dht11_data);
			
			sens_data.env_value=MQ135_GetData();
			
			sens_data.flame_flag=FLAME_IsDetected();

		}

		xQueueSend(Senser_Queue, &sens_data, 0); 

		vTaskDelay(50);
	}
	
}

uint8_t weather_code=0;
uint8_t wifi_temp=0;
bool wifi_is_on = false;
uint8_t weather_auto=0xFF;
uint8_t last_hour=0;
const char *weather_all[39] = { "晴", "晴", "晴", "晴", "多云", "晴间多云", "晴间多云", "大部多云", "大部多云", 
"阴","阵雨", "雷阵雨", "雷阵雨伴有冰雹", "小雨", "中雨", "大雨", "暴雨", "大暴雨", "特大暴雨", "冻雨","雨夹雪", 
"阵雪", "小雪", "中雪", "大雪", "暴雪", "浮尘", "扬沙", "沙尘暴", "强沙尘暴","雾", "霾", "风", "大风", "飓风", 
"热带风暴", "龙卷风", "冷", "热" };


void esp8266_task(void const * argument)
{

	for(;;)
	{
		bool is_checked = lv_obj_has_state(guider_ui.screen_wlan_sw, LV_STATE_CHECKED);
		if(is_checked&&!wifi_is_on)
		{
			if(!ESP8266_Init())
			{
				printf("连接Wi-Fi成功\r\n");
				wifi_is_on=true;
			}			
		}
		else if(!is_checked &&wifi_is_on)
		{
			DIS_Wifi();
			wifi_is_on=false;
		}
	
		if(is_checked && (((sens_data.rtc_time.Hours-weather_auto)%24+24)%24>=3))
		{
			char buff[30];
			taskENTER_CRITICAL();
			GET_Weather(&weather_code,&wifi_temp);
			taskEXIT_CRITICAL();
			
			sprintf(buff, "0:/weather/%d.png", weather_code);
			lv_img_set_src(guider_ui.screen_weather_img,buff);
			if(weather_code<39)
			{
				sprintf(buff, "天气：%s", weather_all[weather_code]);
				lv_label_set_text(guider_ui.screen_weather_label, buff);
			}
			sprintf(buff, "温度：%d℃", wifi_temp);
			lv_label_set_text(guider_ui.screen_tem_label, buff);
			
			weather_auto=sens_data.rtc_time.Hours;
			
		}
		if(lv_obj_has_state(guider_ui.screen_timeauto_sw, LV_STATE_CHECKED)&&last_hour!=sens_data.rtc_time.Hours){
			unsigned long long timeauto=0; 
			
			taskENTER_CRITICAL();
			GET_Time(&timeauto);
			taskEXIT_CRITICAL();
			
			printf("%llu",timeauto);
			if(timeauto!=0)timestamp_to_time(timeauto);
			last_hour=sens_data.rtc_time.Hours;
		}
	
		vTaskDelay(400);

	}
}


	