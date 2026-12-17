#include "Use_Task.h"
#include "ff.h"
/******************************************************************************************************/
/*FreeRTOS配置*/

/*FreeRTOS创建事件*/
EventGroupHandle_t WDG_Event_Handle = NULL;
/*FreeRTOS创建队列句柄*/
QueueHandle_t Senser_Queue =NULL;

/* 任务 配置
 * 包括: 任务句柄
 */
TaskHandle_t AppTaskCreate_Handle = NULL;

TaskHandle_t ESP8266_Task_Handler;
TaskHandle_t SENSOR_DATA_Task_Handler; 
TaskHandle_t LV_GUI_Task_Handler; 
TaskHandle_t MUSIC_Task_Handler; 

TaskHandle_t SYSTEM_MONITOR_Task_Handler;
static void AppTaskCreate(void);
static void lv_gui_task(void *pvParameters);  

SemaphoreHandle_t xEspMutex = NULL;

void FreeRTOS_Task_Init(void)
{
	BaseType_t xReturn = pdPASS;/* 定义一个创建信息返回值，默认为pdPASS */
	/* 创建AppTaskCreate任务 */
	xReturn = xTaskCreate((TaskFunction_t )AppTaskCreate,  /* 任务入口函数 */
						(const char*    )"AppTaskCreate",/* 任务名字 */
						(uint16_t       )256,  /* 任务栈大小 */
						(void*          )NULL,/* 任务入口函数参数 */
						(UBaseType_t    )1, /* 任务的优先级 */
						(TaskHandle_t*  )&AppTaskCreate_Handle);/* 任务控制块指针 */ 
	/* 启动任务调度 */           
	if(pdPASS == xReturn)
	vTaskStartScheduler();   /* 启动任务，开启调度 */
	else
	return;
}


/***********************************************************************
  * @ 函数名  ： AppTaskCreate
  * @ 功能说明： 为了方便管理，所有的任务创建函数都放在这个函数里面
  * @ 参数    ： 无  
  * @ 返回值  ： 无
  **********************************************************************/
static void AppTaskCreate(void)
{
	BaseType_t xReturn=pdPASS; /* 定义一个创建信息返回值，默认为pdPASS */
	
	taskENTER_CRITICAL();	//进入临界区
	
	Senser_Queue = xQueueCreate((UBaseType_t ) 20,/* 消息队列的长度 */ 
							    (UBaseType_t ) sizeof(SensorData_t));/* 消息的大小 */ 
	
	
	
	xTaskCreate((TaskFunction_t)Sensor_Data_task, /* 任务入口函数 */
				(const char*   )"Sensor_Data_task", /* 任务名字 */
				(uint16_t      )256, /* 任务栈大小 */
				(void*		   )NULL, /* 任务入口函数参数 */
				(UBaseType_t   )3, /* 任务优先级 */
				(TaskHandle_t*  )&SENSOR_DATA_Task_Handler); /* 任务控制块指针 */
				
	xTaskCreate((TaskFunction_t)esp8266_task, 
				(const char*   )"esp8266_task", 
				(uint16_t      )512, 
				(void*		   )NULL, 
				(UBaseType_t   )3, 
				(TaskHandle_t*  )&ESP8266_Task_Handler); 
				
	xTaskCreate((TaskFunction_t)music_task, 
				(const char*   )"music_task", 
				(uint16_t      )2048, 
				(void*		   )NULL, 
				(UBaseType_t   )5, 
				(TaskHandle_t*  )&MUSIC_Task_Handler); 
	
	xTaskCreate((TaskFunction_t)lv_gui_task, 
				(const char*   )"lv_gui_task", 
				(uint16_t      )1100, 
				(void*		   )NULL, 
				(UBaseType_t   )4, 
				(TaskHandle_t*  )&LV_GUI_Task_Handler); 
				
				
	if (MUSIC_Task_Handler != NULL) {
        vTaskSuspend(MUSIC_Task_Handler);
    }			
	
	vTaskDelete(AppTaskCreate_Handle);
				
	taskEXIT_CRITICAL();	//退出临界区
}

/**
 * @brief       LVGL运行例程
 * @param       pvParameters : 传入参数(未用到)
 * @retval      无
 */
lv_ui guider_ui;
SemaphoreHandle_t xLVGL = NULL;
static void lv_gui_task(void *pvParameters)
{
	xLVGL=xSemaphoreCreateMutex(); 

	setup_ui(&guider_ui);
   	events_init(&guider_ui);

    while(1)
    {
		
		if(pdTRUE == xSemaphoreTake(xLVGL, portMAX_DELAY))
		{
			lv_timer_handler();
			xSemaphoreGive(xLVGL);
		}

         /* LVGL计时器 */
        vTaskDelay(5);
    }
}

