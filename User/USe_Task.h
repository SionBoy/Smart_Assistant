#ifndef __USE_TASK_H
#define __USE_TASK_H

#include "stm32f4xx_hal.h"
#include <stdio.h>

// FreeRTOS头文件
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "event_groups.h"
#include "semphr.h"

//LVGL头文件
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"

#include "gui_guider.h"
#include "events_init.h"

#include "./led/bsp_led.h"
#include "./beep/bsp_beep.h"   
#include "Use_Sensor_Task.h"
#include "./iwdg/bsp_iwdg.h"
#include "./wm8978/mp3.h"


extern lv_ui guider_ui;
extern QueueHandle_t Senser_Queue;
extern EventGroupHandle_t WDG_Event_Handle;
extern SemaphoreHandle_t xLVGL;
void FreeRTOS_Task_Init(void);
void system_monitor_task(void *pv);

#endif
