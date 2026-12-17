#include "./max30102/user_heart.h"
#include "max30102.h"

#define MAX_BRIGHTNESS 255

/* ---------- 全局缓冲与算法变量 ---------- */
uint32_t aun_ir_buffer[500];
uint32_t aun_red_buffer[500];
int32_t n_sp02;
int8_t ch_spo2_valid;
int32_t n_heart_rate;
int8_t ch_hr_valid;
uint8_t temp[6];
int i;

/* 状态变量（静态以保持调用间状态） */
static int32_t n_brightness = 0;
static uint32_t un_min = 0x3FFFF;
static uint32_t un_max = 0;
static uint32_t un_prev_data = 0;

/* 输出（直接显示） */
static uint8_t dis_hr = 0, dis_spo2 = 0;

/* ---------- 初始化：填充 500 个样本 + 记录信号范围 ---------- */
void MAX30102_Data_Init(void)
{
    n_brightness = 0;
    un_min = 0x3FFFF;
    un_max = 0;
    dis_hr = 0;
    dis_spo2 = 0;

    for (i = 0; i < 500; i++)
    {
        while (HAL_GPIO_ReadPin(MAX30102_INT_GPIO_PORT, MAX30102_INT_GPIO_PIN) == GPIO_PIN_SET)
            ; /* 等待中断引脚变低 */

        max30102_FIFO_ReadBytes(REG_FIFO_DATA, temp);

        aun_red_buffer[i] = (uint32_t)((temp[0] & 0x03) << 16) | (uint32_t)(temp[1] << 8) | temp[2];
        aun_ir_buffer[i]  = (uint32_t)((temp[3] & 0x03) << 16) | (uint32_t)(temp[4] << 8) | temp[5];

        if (un_min > aun_red_buffer[i])
            un_min = aun_red_buffer[i];
        if (un_max < aun_red_buffer[i])
            un_max = aun_red_buffer[i];
    }
    un_prev_data = aun_red_buffer[499];

    maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, 500, aun_red_buffer,
                                           &n_sp02, &ch_spo2_valid,
                                           &n_heart_rate, &ch_hr_valid);
}

/* ---------- 获取最新心率/血氧（执行一次主循环滑动窗口） ---------- */
void Get_MAX30102_Data(uint8_t *hr, uint8_t *spo2)
{
    float f_temp;

    /* 1. 移动窗口并更新 min/max */
    un_min = 0x3FFFF;
    un_max = 0;
    for (i = 100; i < 500; i++)
    {
        aun_red_buffer[i - 100] = aun_red_buffer[i];
        aun_ir_buffer[i - 100]  = aun_ir_buffer[i];

        if (un_min > aun_red_buffer[i])
            un_min = aun_red_buffer[i];
        if (un_max < aun_red_buffer[i])
            un_max = aun_red_buffer[i];
    }

    /* 2. 读取 100 个新样本（带亮度计算） */
    for (i = 400; i < 500; i++)
    {
        un_prev_data = aun_red_buffer[i - 1];   /* 记录上一个值（用于亮度计算） */

        while (HAL_GPIO_ReadPin(MAX30102_INT_GPIO_PORT, MAX30102_INT_GPIO_PIN) == GPIO_PIN_SET)
            ; /* 等待中断引脚变低 */

        max30102_FIFO_ReadBytes(REG_FIFO_DATA, temp);

        aun_red_buffer[i] = (uint32_t)((temp[0] & 0x03) << 16) | (uint32_t)(temp[1] << 8) | temp[2];
        aun_ir_buffer[i]  = (uint32_t)((temp[3] & 0x03) << 16) | (uint32_t)(temp[4] << 8) | temp[5];

    
        if (un_max != un_min)
        {
            if (aun_red_buffer[i] > un_prev_data)
            {
                f_temp = (float)(aun_red_buffer[i] - un_prev_data) / (float)(un_max - un_min) * MAX_BRIGHTNESS;
                n_brightness -= (int)f_temp;
                if (n_brightness < 0) n_brightness = 0;
            }
            else
            {
                f_temp = (float)(un_prev_data - aun_red_buffer[i]) / (float)(un_max - un_min) * MAX_BRIGHTNESS;
                n_brightness += (int)f_temp;
                if (n_brightness > MAX_BRIGHTNESS) n_brightness = MAX_BRIGHTNESS;
            }
        }
    }

    /* 3. 运行算法 */
    maxim_heart_rate_and_oxygen_saturation(aun_ir_buffer, 500, aun_red_buffer,
                                           &n_sp02, &ch_spo2_valid,
                                           &n_heart_rate, &ch_hr_valid);

 
    if (ch_hr_valid && ch_spo2_valid && n_heart_rate < 120 && n_sp02 < 101)
    {
        dis_hr = (uint8_t)n_heart_rate;
        dis_spo2 = (uint8_t)n_sp02;
    }
    else
    {
        dis_hr = 0;
        dis_spo2 = 0;
    }

    *hr = dis_hr;
    *spo2 = dis_spo2;
}

