/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#ifndef GUI_GUIDER_H
#define GUI_GUIDER_H
#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

typedef struct
{
  
	lv_obj_t *screen;
	bool screen_del;
	lv_obj_t *screen_lv_time2;
	lv_obj_t *screen_lv_time1;
	lv_obj_t *screen_alarm_imgbtn;
	lv_obj_t *screen_alarm_imgbtn_label;
	lv_obj_t *screen_calendar_imgbtn;
	lv_obj_t *screen_calendar_imgbtn_label;
	lv_obj_t *screen_calendar_label;
	lv_obj_t *screen_alarm_label;
	lv_obj_t *screen_lacal_img;
	lv_obj_t *screen_weather_img;
	lv_obj_t *screen_temhum_img;
	lv_obj_t *screen_weather_label;
	lv_obj_t *screen_lacal_label;
	lv_obj_t *screen_tem_label;
	lv_obj_t *screen_heart_img;
	lv_obj_t *screen_o2_img;
	lv_obj_t *screen_o2_label;
	lv_obj_t *screen_heart_label;
	lv_obj_t *screen_health_label;
	lv_obj_t *screen_env_imgbtn;
	lv_obj_t *screen_env_imgbtn_label;
	lv_obj_t *screen_env_label;
	lv_obj_t *screen_music_imgbtn;
	lv_obj_t *screen_music_imgbtn_label;
	lv_obj_t *screen_setting_imgbtn;
	lv_obj_t *screen_setting_imgbtn_label;
	lv_obj_t *screen_music_label;
	lv_obj_t *screen_setting_label;
	lv_obj_t *screen_timeset_cont;
	lv_obj_t *screen_timeset_win;
	lv_obj_t *screen_timeset_win_item0;
	lv_obj_t *screen_ta_1;
	lv_obj_t *screen_ta_2;
	lv_obj_t *screen_ta_3;
	lv_obj_t *screen_ta_4;
	lv_obj_t *screen_ta_5;
	lv_obj_t *screen_alarm_cont;
	lv_obj_t *screen_alarm_win;
	lv_obj_t *screen_alarm_win_item0;
	lv_obj_t *screen_alarm_hour_label;
	lv_obj_t *screen_alarm_min_label;
	lv_obj_t *screen_hour_roller;
	lv_obj_t *screen_minute_roller;
	lv_obj_t *screen_calendar_cont;
	lv_obj_t *screen_calendar_1;
	lv_obj_t *screen_calendar_return;
	lv_obj_t *screen_env_cont;
	lv_obj_t *screen_env_win;
	lv_obj_t *screen_env_win_item0;
	lv_obj_t *screen_tem_labe;
	lv_obj_t *screen_temval_label;
	lv_obj_t *screen_hum_label;
	lv_obj_t *screen_humval_label;
	lv_obj_t *screen_air_5;
	lv_obj_t *screen_airval_label;
	lv_obj_t *screen_fire_label;
	lv_obj_t *screen_firval_sw;
	lv_obj_t *screen_setting_cont;
	lv_obj_t *screen_wlan_label;
	lv_obj_t *screen_wlan_sw;
	lv_obj_t *screen_wlan_symlabel;
	lv_obj_t *screen_timeauto_label;
	lv_obj_t *screen_timeauto_img;
	lv_obj_t *screen_timeauto_sw;
	lv_obj_t *screen_view_label;
	lv_obj_t *screen_viewlabel;
	lv_obj_t *screen_setreturn_label;
	lv_obj_t *screen_warning_cont;
	lv_obj_t *screen_warning_win;
	lv_obj_t *screen_warning_win_item0;
	lv_obj_t *screen_warning_label;
	lv_obj_t *screen_music_cont;
	lv_obj_t *screen_music_control;
	lv_obj_t *screen_music_last_btn;
	lv_obj_t *screen_music_last_btn_label;
	lv_obj_t *screen_music_play_btn;
	lv_obj_t *screen_music_play_btn_label;
	lv_obj_t *screen_music_next_btn;
	lv_obj_t *screen_music_next_btn_label;
	lv_obj_t *screen_music_return;
	lv_obj_t *screen_music_return_label;
	lv_obj_t *screen_music_roller;
	lv_obj_t *g_kb_top_layer;
}lv_ui;

typedef void (*ui_setup_scr_t)(lv_ui * ui);

void ui_init_style(lv_style_t * style);

void ui_load_scr_animation(lv_ui *ui, lv_obj_t ** new_scr, bool new_scr_del, bool * old_scr_del, ui_setup_scr_t setup_scr,
                           lv_scr_load_anim_t anim_type, uint32_t time, uint32_t delay, bool is_clean, bool auto_del);

void ui_animation(void * var, int32_t duration, int32_t delay, int32_t start_value, int32_t end_value, lv_anim_path_cb_t path_cb,
                       uint16_t repeat_cnt, uint32_t repeat_delay, uint32_t playback_time, uint32_t playback_delay,
                       lv_anim_exec_xcb_t exec_cb, lv_anim_start_cb_t start_cb, lv_anim_ready_cb_t ready_cb, lv_anim_deleted_cb_t deleted_cb);


void init_scr_del_flag(lv_ui *ui);

void setup_ui(lv_ui *ui);

void init_keyboard(lv_ui *ui);

extern lv_ui guider_ui;


void setup_scr_screen(lv_ui *ui);
LV_IMG_DECLARE(_main_alarm_alpha_64x64);
LV_IMG_DECLARE(_main_calendar_alpha_64x64);
LV_IMG_DECLARE(_lacal_alpha_48x48);
LV_IMG_DECLARE(_tem_alpha_48x48);
LV_IMG_DECLARE(_main_heart_alpha_64x64);
LV_IMG_DECLARE(_main_o2_alpha_64x64);
LV_IMG_DECLARE(_environment_alpha_64x64);
LV_IMG_DECLARE(_music_alpha_64x64);
LV_IMG_DECLARE(_setting_alpha_64x64);
LV_IMG_DECLARE(_time_alpha_48x48);

LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_18)
LV_FONT_DECLARE(lv_font_AlimamaShuHei_40)
LV_FONT_DECLARE(lv_font_montserratMedium_18)
LV_FONT_DECLARE(lv_font_montserratMedium_12)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_12)


#ifdef __cplusplus
}
#endif
#endif
