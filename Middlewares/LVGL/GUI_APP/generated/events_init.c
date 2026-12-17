/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "events_init.h"
#include <stdio.h>
#include "lvgl.h"
#include "Use_Sensor_Task.h"
#include "./wm8978/mp3.h"

#if LV_USE_GUIDER_SIMULATOR && LV_USE_FREEMASTER
#include "freemaster_client.h"
#endif


static void screen_lv_time1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        lv_obj_clear_flag(guider_ui.screen_timeset_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_alarm_imgbtn_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        lv_obj_clear_flag(guider_ui.screen_alarm_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_calendar_imgbtn_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
		lv_calendar_set_today_date(guider_ui.screen_calendar_1, r_sens_queue.rtc_date.Year+2000, r_sens_queue.rtc_date.Month, r_sens_queue.rtc_date.Date);
		lv_calendar_set_showed_date(guider_ui.screen_calendar_1, r_sens_queue.rtc_date.Year+2000, r_sens_queue.rtc_date.Month);
		lv_calendar_date_t date_arr[1];
		date_arr[0].year  = r_sens_queue.rtc_date.Year+2000;
		date_arr[0].month = r_sens_queue.rtc_date.Month;
		date_arr[0].day   = r_sens_queue.rtc_date.Date;
		lv_calendar_set_highlighted_dates(guider_ui.screen_calendar_1, date_arr, 1);
        lv_obj_clear_flag(guider_ui.screen_calendar_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

extern uint8_t env_flag;
static void screen_env_imgbtn_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
		env_flag=1;
        lv_obj_clear_flag(guider_ui.screen_env_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

extern TaskHandle_t MUSIC_Task_Handler; /* 来自 Use_Task.c */
static void screen_music_imgbtn_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
		vTaskResume(MUSIC_Task_Handler);
		mp3Player_Resume();
		lv_label_set_text(guider_ui.screen_music_play_btn_label, "" LV_SYMBOL_PAUSE "  ");
        lv_obj_clear_flag(guider_ui.screen_music_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_setting_imgbtn_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        lv_obj_clear_flag(guider_ui.screen_setting_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_timeset_win_item0_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        lv_obj_add_flag(guider_ui.screen_timeset_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_alarm_win_item0_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
		// 1. 获取小时和分钟滚轮当前字符串
        char hour_str[4], min_str[4];
        lv_roller_get_selected_str(guider_ui.screen_hour_roller, hour_str, sizeof(hour_str));
        lv_roller_get_selected_str(guider_ui.screen_minute_roller, min_str, sizeof(min_str));

        // 2. 转为数值
        uint8_t alarm_hour = (uint8_t)atoi(hour_str);
        uint8_t alarm_min  = (uint8_t)atoi(min_str);

        // TODO: 在此设置闹钟变量/RTC硬件闹钟
        RTC_AlarmSet(alarm_hour,alarm_min,0);
        lv_obj_add_flag(guider_ui.screen_alarm_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_calendar_return_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        lv_obj_add_flag(guider_ui.screen_calendar_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_env_win_item0_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
		env_flag=0;
        lv_obj_add_flag(guider_ui.screen_env_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_setreturn_label_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        lv_obj_add_flag(guider_ui.screen_setting_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

extern __IO uint8_t mpu_tem;
static void screen_warning_win_item0_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
		Alarmflag=0;
		/* Stop buzzer output */
        BEEP_OFF;
		mpu_tem=10;
        lv_obj_add_flag(guider_ui.screen_warning_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

static void screen_wlan_sw_event_handler (lv_event_t *e)
{
	lv_event_code_t code = lv_event_get_code(e);
	switch (code) {
    case LV_EVENT_VALUE_CHANGED:
    {
		lv_obj_t *wlan_sw  = lv_event_get_target(e);
		if(lv_obj_has_state(wlan_sw , LV_STATE_CHECKED))
		{
			lv_obj_clear_state(guider_ui.screen_timeauto_sw, LV_STATE_DISABLED);	
		}			
		else
		{
			lv_obj_clear_state(guider_ui.screen_timeauto_sw, LV_STATE_CHECKED);
			lv_obj_add_state(guider_ui.screen_timeauto_sw, LV_STATE_DISABLED);
		}
        break;
    }
    default:
        break;
    }
}

static bool is_playing = true;
static void screen_music_play_btn_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
	
    switch (code) {
    case LV_EVENT_CLICKED:
    {
		if (is_playing)
		{
			// 正在播放 -> 暂停
			mp3Player_Pause();
			lv_label_set_text(guider_ui.screen_music_play_btn_label, "" LV_SYMBOL_PLAY "  ");
			is_playing = false;
		}
		else
		{
			// 暂停中 -> 恢复
			mp3Player_Resume();
			lv_label_set_text(guider_ui.screen_music_play_btn_label, "" LV_SYMBOL_PAUSE "  ");
			is_playing = true;
		}
        break;
    }
    default:
        break;
    }
}

static void screen_music_return_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
		vTaskSuspend(MUSIC_Task_Handler);
		mp3Player_Pause();
		is_playing = false;
//		MAX30102_Init();
//		MAX30102_Data_Init();
        lv_obj_add_flag(guider_ui.screen_music_cont, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}
static void screen_music_last_btn_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        mp3Player_Prev();
        break;
    }
    default:
        break;
    }
}

static void screen_music_next_btn_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        mp3Player_Next();
        break;
    }
    default:
        break;
    }
}

static void screen_music_roller_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *roller = lv_event_get_target(e);
        int sel = lv_roller_get_selected(roller); /* 获取索引 */
        /* 发起跳转请求到播放器（线程安全） */
        mp3Player_JumpTo(sel);
        /* 更新播放按钮为播放状态（需取得 xLVGL）*/
        if (xLVGL && xSemaphoreTake(xLVGL, pdMS_TO_TICKS(200))) {
            lv_label_set_text(guider_ui.screen_music_play_btn_label, "" LV_SYMBOL_PAUSE "  ");
            xSemaphoreGive(xLVGL);
        }
    }
}

void events_init_screen (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_lv_time1, screen_lv_time1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_alarm_imgbtn, screen_alarm_imgbtn_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_calendar_imgbtn, screen_calendar_imgbtn_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_env_imgbtn, screen_env_imgbtn_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_music_imgbtn, screen_music_imgbtn_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_setting_imgbtn, screen_setting_imgbtn_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_timeset_win_item0, screen_timeset_win_item0_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_alarm_win_item0, screen_alarm_win_item0_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_calendar_return, screen_calendar_return_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_env_win_item0, screen_env_win_item0_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_setreturn_label, screen_setreturn_label_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_warning_win_item0, screen_warning_win_item0_event_handler, LV_EVENT_ALL, ui);
	lv_obj_add_event_cb(ui->screen_wlan_sw, screen_wlan_sw_event_handler, LV_EVENT_ALL, ui);
	lv_obj_add_event_cb(ui->screen_music_play_btn, screen_music_play_btn_event_handler, LV_EVENT_ALL, ui);
	lv_obj_add_event_cb(ui->screen_music_return, screen_music_return_event_handler, LV_EVENT_ALL, ui);
	lv_obj_add_event_cb(ui->screen_music_last_btn, screen_music_last_btn_event_handler, LV_EVENT_ALL, ui);
	lv_obj_add_event_cb(ui->screen_music_next_btn, screen_music_next_btn_event_handler, LV_EVENT_ALL, ui);
	lv_obj_add_event_cb(ui->screen_music_roller, screen_music_roller_event_handler, LV_EVENT_ALL, ui);
}


void events_init(lv_ui *ui)
{

}
