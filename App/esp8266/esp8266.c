#include "./esp8266/esp8266.h"
#include "./SYSTEM/delay/delay.h"



uint8_t ESP8266_Init(void)
{
	ESP8266_USART_Config();

	ESP8266_Cmd("+++");
	Usart_SendString("退出透传模式\r\n");

	ESP8266_Cmd("AT\r\n");
	Usart_SendString("AT测试\r\n");
	
	Usart_SendString((uint8_t*)esp8266_usart_rx_buff);
	if(strstr(esp8266_usart_rx_buff,"OK\r\n")!=NULL)
	{
		Usart_SendString("模块正常\r\n");
	}
	else 
	{
		Usart_SendString("模块异常\r\n");
		return 1;
	}
	
	ESP8266_Cmd("AT+RST\r\n");
	Usart_SendString("模块复位\r\n");
	
	ESP8266_Cmd("AT+CWMODE=1\r\n");
	Usart_SendString("开始连接wifi\r\n");
	
	ESP8266_Cmd("AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\"\r\n");
	Usart_SendString("正在连接wifi...\r\n");
	delay_ms(500);
	
	uint8_t conn_flag = 0;
    uint8_t ip_flag = 0;
    unsigned int start_time = 0;
	Usart_SendString((uint8_t*)esp8266_usart_rx_buff);
	// 轮询检测WiFi连接状态
	while(start_time < 3000)
    {
			
        if(strstr(esp8266_usart_rx_buff, "WIFI CONNECTED") != NULL) conn_flag = 1;
        if(strstr(esp8266_usart_rx_buff, "WIFI GOT IP") != NULL) ip_flag = 1;
        if(conn_flag && ip_flag) break;  // 两个标识都出现，提前退出轮询
        delay_ms(10);
        start_time += 10;
    }
	if(conn_flag && ip_flag)
    {
        Usart_SendString("WiFi连接成功\r\n");
    }
    else
    {
        Usart_SendString("WiFi连接失败，超时/参数错误\r\n");
    }
	ESP8266_Cmd("AT+CIPMUX=0\r\n");
	Usart_SendString("开启单连接模式\r\n");
	if (strstr (esp8266_usart_rx_buff,"OK\r\n") !=NULL )
	{
		Usart_SendString("单连接模式正常\r\n");
	}
	else
	{
		Usart_SendString("单连接模式异常\r\n");
		return 1;
	}
	delay_ms(800);
	return 0;
}

void GET_Time(uint64_t *time)
{
	ESP8266_Cmd("AT+CIPSTART=\"TCP\",\"api.pinduoduo.com\",80\r\n");
	Usart_SendString("开启连接时间服务器\r\n");
	delay_ms(800);
	Usart_SendString(esp8266_usart_rx_buff);
	if (strstr (esp8266_usart_rx_buff,"OK\r\n") !=NULL )
	{
		Usart_SendString("服务器连接正常\r\n");
	}
	else
	{
		Usart_SendString("服务器连接失败\r\n");
		return;
	}
	ESP8266_Cmd("AT+CIPMODE=1\r\n");
	Usart_SendString("开启透传模式\r\n");
	delay_ms(800);
	if (strstr (esp8266_usart_rx_buff,"OK\r\n") !=NULL )
	{
		Usart_SendString("透传模式正常\r\n");
	}
	else
	{
		Usart_SendString("透传模式异常\r\n");
		return;
	}
	ESP8266_Cmd("AT+CIPSEND\r\n");
	Usart_SendString("开始透传数据\r\n");
	ESP8266_Cmd("GET http://api.pinduoduo.com/api/server/_stm\r\n");
	delay_ms (1000);	
	Usart_SendString((uint8_t*)esp8266_usart_rx_buff);
	uint8_t *p=NULL;
	p=strstr (esp8266_usart_rx_buff,"server_time");
	if (p!=NULL)
	{
		sscanf (p+13,"%lld",time);
		printf("\r\n提取到的时间:%lld\r\n",*time);
	}
	else
	{
		Usart_SendString("时间提取失败");
	}
	ESP8266_Cmd("+++");
	Usart_SendString("退出透传模式\r\n");
	delay_ms (200);
	
	ESP8266_Cmd("AT+CIPCLOSE\r\n");
	Usart_SendString("关闭连接\r\n");
	delay_ms(400);
}
void GET_Weather(uint8_t *code,uint8_t *temperature)
{
	ESP8266_Cmd("AT+CIPSTART=\"TCP\",\"api.seniverse.com\",80\r\n");
	Usart_SendString("开启连接天气服务器\r\n");
	delay_ms(800);
	Usart_SendString(esp8266_usart_rx_buff);
	if (strstr (esp8266_usart_rx_buff,"OK\r\n") !=NULL )
	{
		Usart_SendString("服务器连接正常\r\n");
	}
	else
	{
		Usart_SendString("服务器连接失败\r\n");
		return;
	}
	ESP8266_Cmd("AT+CIPMODE=1\r\n");
	Usart_SendString("开启透传模式\r\n");
	delay_ms(800);
	if (strstr (esp8266_usart_rx_buff,"OK\r\n") !=NULL )
	{
		Usart_SendString("透传模式正常\r\n");
	}
	else
	{
		Usart_SendString("透传模式异常\r\n");
		return;
	}
	ESP8266_Cmd("AT+CIPSEND\r\n");
	Usart_SendString("开始透传数据\r\n");
	ESP8266_Cmd("GET https://api.seniverse.com/v3/weather/now.json?key=YOUR_API_KEY&location=nanchang&language=en&unit=c\r\n");
	delay_ms (1000);	
	Usart_SendString((uint8_t*)esp8266_usart_rx_buff);
	
	uint8_t *p=NULL;
	p=strstr (esp8266_usart_rx_buff,"code");
	if (p!=NULL)
	{
		sscanf (p+7,"%d",code);
		printf("\r\n提取到的天气代码:%d\r\n",*code);
	}
	else
	{
		Usart_SendString("天气代码提取失败\r\n");
	}
	p=strstr (esp8266_usart_rx_buff,"temperature");
	if (p!=NULL)
	{
		sscanf (p+14,"%d",temperature);
		printf("\r\n提取到的温度:%d\r\n",*temperature);
	}
	else
	{
		Usart_SendString("温度提取失败\r\n");
	}
	ESP8266_Cmd("+++");
	Usart_SendString("退出透传模式\r\n");
	delay_ms (400);
	
	ESP8266_Cmd("AT+CIPCLOSE\r\n");
	delay_ms (400);
	Usart_SendString("关闭连接\r\n");
}

void DIS_Wifi(void)
{
	ESP8266_Cmd("AT+CWQAP\r\n");
	delay_ms(800);
	Usart_SendString(esp8266_usart_rx_buff);
}


