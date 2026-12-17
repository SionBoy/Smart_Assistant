/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "lvgl.h"
#include <stdio.h>
#include "gui_guider.h"
#include "events_init.h"
#include "widgets_init.h"
#include "custom.h"
#include "Use_Sensor_Task.h"


lv_calendar_date_t screen_calendar_1_today;
lv_calendar_date_t screen_calendar_1_highlihted_days[1];


static void Beep_ring(uint8_t beep_freq)
{
	uint8_t beep_ctr = 0;
	if(beep_ctr <= beep_freq) {
        beep_ctr++;
        BEEP_TOGGLE;
    }
}
/**************************timer_cb**************************/
lv_timer_t *date_time;
const char *week_buf[7] = {"一","二","三","四","五","六","七"};
uint8_t heart_cnt=0;
uint8_t env_flag=0;
uint8_t temp_flag_mpu=0;
__IO uint8_t mpu_tem=0;
static void date_time_cb(lv_timer_t * timer)
{
    /*Get current time*/
    char tbuff[40];
	
    if(xQueueReceive(Senser_Queue,&r_sens_queue,0)==pdPASS){
        sprintf(tbuff, "%02d:%02d:%02d", r_sens_queue.rtc_time.Hours,r_sens_queue.rtc_time.Minutes,r_sens_queue.rtc_time.Seconds);
        lv_label_set_text(guider_ui.screen_lv_time1, tbuff);

        sprintf(tbuff, "%04d/%02d/%02d   星期%s", r_sens_queue.rtc_date.Year+2000,r_sens_queue.rtc_date.Month,r_sens_queue.rtc_date.Date,
                    week_buf[r_sens_queue.rtc_date.WeekDay-1]);
        lv_label_set_text(guider_ui.screen_lv_time2, tbuff);
		

		sprintf(tbuff, "%d bpm", r_sens_queue.Hr_Data);
		lv_label_set_text(guider_ui.screen_heart_label,tbuff);
		sprintf(tbuff, "%d %%", r_sens_queue.Spo2_Data);
		lv_label_set_text(guider_ui.screen_o2_label,tbuff);
		
		if(env_flag){
			sprintf(tbuff, "%d℃", r_sens_queue.dht11_data.temp_int);
			lv_label_set_text(guider_ui.screen_temval_label, tbuff); 
			sprintf(tbuff, "%d%%", r_sens_queue.dht11_data.humi_int);
			lv_label_set_text(guider_ui.screen_humval_label, tbuff);
			
			if(r_sens_queue.env_value<=30)sprintf(tbuff, "%s", "优");
			else if(r_sens_queue.env_value>30&&r_sens_queue.env_value<=60) sprintf(tbuff, "%s", "良");
			else  sprintf(tbuff, "%s", "差");
		
			lv_label_set_text(guider_ui.screen_airval_label, tbuff);	
		}
	
		if(r_sens_queue.flame_flag==1 && lv_obj_has_state(guider_ui.screen_firval_sw, LV_STATE_CHECKED))
		{
			lv_obj_clear_flag(guider_ui.screen_warning_cont, LV_OBJ_FLAG_HIDDEN);
			lv_label_set_text(guider_ui.screen_warning_label, "Fire detected");
			Beep_ring(100);
		}
		else if((r_sens_queue.mpu6050_data.roll<-50 || r_sens_queue.mpu6050_data.roll>50
				|| r_sens_queue.mpu6050_data.pitch<-50 || r_sens_queue.mpu6050_data.pitch>50
				|| r_sens_queue.mpu6050_data.yaw<-50 || r_sens_queue.mpu6050_data.yaw>50) 
				&& mpu_tem==0)
		{
			lv_obj_clear_flag(guider_ui.screen_warning_cont, LV_OBJ_FLAG_HIDDEN);
			lv_label_set_text(guider_ui.screen_warning_label, "Falling down");
			Beep_ring(100);
		}
		else if(Alarmflag)
		{
			lv_obj_clear_flag(guider_ui.screen_warning_cont, LV_OBJ_FLAG_HIDDEN);
			lv_label_set_text(guider_ui.screen_warning_label, "Alarm going off");
			Beep_ring(100);
		}
		mpu_tem=mpu_tem>0?--mpu_tem:0;
        memset(tbuff, 0, sizeof(tbuff));
    }
}



/**************************Screen construction functions**************************/
void setup_scr_screen(lv_ui *ui)
{
    //Write codes screen
    ui->screen = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen, 800, 480);
    lv_obj_set_scrollbar_mode(ui->screen, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen, lv_color_hex(0x1f8690), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_lv_time2
    ui->screen_lv_time2 = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_lv_time2, "2025/12/01   星期一");
    lv_label_set_long_mode(ui->screen_lv_time2, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_lv_time2, 180, 130);
    lv_obj_set_size(ui->screen_lv_time2, 200, 20);

    //Write style for screen_lv_time2, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_lv_time2, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_lv_time2, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_lv_time2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_lv_time2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_lv_time2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_lv_time1
    ui->screen_lv_time1 = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_lv_time1, "14:30:00");
    lv_label_set_long_mode(ui->screen_lv_time1, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_lv_time1, 80, 60);
    lv_obj_set_size(ui->screen_lv_time1, 400, 100);
    lv_obj_add_flag(ui->screen_lv_time1, LV_OBJ_FLAG_CLICKABLE);

    //Write style for screen_lv_time1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_lv_time1, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_lv_time1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_lv_time1, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_lv_time1, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_lv_time1, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_lv_time1, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_lv_time1, &lv_font_AlimamaShuHei_40, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_lv_time1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_lv_time1, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_lv_time1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_lv_time1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_lv_time1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_lv_time1, 20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_lv_time1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_lv_time1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_lv_time1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_lv_time1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_alarm_imgbtn
    ui->screen_alarm_imgbtn = lv_imgbtn_create(ui->screen);
    lv_obj_add_flag(ui->screen_alarm_imgbtn, LV_OBJ_FLAG_CHECKABLE);
    lv_imgbtn_set_src(ui->screen_alarm_imgbtn, LV_IMGBTN_STATE_RELEASED, NULL, &_main_alarm_alpha_64x64, NULL);
    ui->screen_alarm_imgbtn_label = lv_label_create(ui->screen_alarm_imgbtn);
    lv_label_set_text(ui->screen_alarm_imgbtn_label, "");
    lv_label_set_long_mode(ui->screen_alarm_imgbtn_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_alarm_imgbtn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_alarm_imgbtn, 0, LV_STATE_DEFAULT);
    lv_obj_set_pos(ui->screen_alarm_imgbtn, 523, 65);
    lv_obj_set_size(ui->screen_alarm_imgbtn, 64, 64);

    //Write style for screen_alarm_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_alarm_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_alarm_imgbtn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_alarm_imgbtn, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_alarm_imgbtn, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_alarm_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_alarm_imgbtn, true, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_alarm_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_alarm_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_img_recolor_opa(ui->screen_alarm_imgbtn, 38, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_recolor(ui->screen_alarm_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_opa(ui->screen_alarm_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_alarm_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_alarm_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_alarm_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_alarm_imgbtn, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_alarm_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_img_recolor_opa(ui->screen_alarm_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_img_opa(ui->screen_alarm_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_alarm_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_alarm_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_alarm_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_alarm_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_alarm_imgbtn, Part: LV_PART_MAIN, State: LV_IMGBTN_STATE_RELEASED.
    lv_obj_set_style_img_recolor_opa(ui->screen_alarm_imgbtn, 0, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);
    lv_obj_set_style_img_opa(ui->screen_alarm_imgbtn, 255, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);

    //Write codes screen_calendar_imgbtn
    ui->screen_calendar_imgbtn = lv_imgbtn_create(ui->screen);
    lv_obj_add_flag(ui->screen_calendar_imgbtn, LV_OBJ_FLAG_CHECKABLE);
    lv_imgbtn_set_src(ui->screen_calendar_imgbtn, LV_IMGBTN_STATE_RELEASED, NULL, &_main_calendar_alpha_64x64, NULL);
    ui->screen_calendar_imgbtn_label = lv_label_create(ui->screen_calendar_imgbtn);
    lv_label_set_text(ui->screen_calendar_imgbtn_label, "");
    lv_label_set_long_mode(ui->screen_calendar_imgbtn_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_calendar_imgbtn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_calendar_imgbtn, 0, LV_STATE_DEFAULT);
    lv_obj_set_pos(ui->screen_calendar_imgbtn, 663, 65);
    lv_obj_set_size(ui->screen_calendar_imgbtn, 64, 64);

    //Write style for screen_calendar_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_calendar_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_calendar_imgbtn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_calendar_imgbtn, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_calendar_imgbtn, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_calendar_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_calendar_imgbtn, true, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_calendar_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_calendar_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_img_recolor_opa(ui->screen_calendar_imgbtn, 38, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_recolor(ui->screen_calendar_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_opa(ui->screen_calendar_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_calendar_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_calendar_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_calendar_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_calendar_imgbtn, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_calendar_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_img_recolor_opa(ui->screen_calendar_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_img_opa(ui->screen_calendar_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_calendar_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_calendar_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_calendar_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_calendar_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_calendar_imgbtn, Part: LV_PART_MAIN, State: LV_IMGBTN_STATE_RELEASED.
    lv_obj_set_style_img_recolor_opa(ui->screen_calendar_imgbtn, 0, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);
    lv_obj_set_style_img_opa(ui->screen_calendar_imgbtn, 255, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);

    //Write codes screen_calendar_label
    ui->screen_calendar_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_calendar_label, "日历");
    lv_label_set_long_mode(ui->screen_calendar_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_calendar_label, 675, 132);
    lv_obj_set_size(ui->screen_calendar_label, 40, 20);

    //Write style for screen_calendar_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_calendar_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_calendar_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_calendar_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_calendar_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_calendar_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_alarm_label
    ui->screen_alarm_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_alarm_label, "闹钟");
    lv_label_set_long_mode(ui->screen_alarm_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_alarm_label, 495, 60);
    lv_obj_set_size(ui->screen_alarm_label, 250, 100);

    //Write style for screen_alarm_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_alarm_label, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_alarm_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_alarm_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_alarm_label, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_alarm_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_alarm_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_alarm_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_alarm_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_alarm_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_alarm_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_alarm_label, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_alarm_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_alarm_label, 72, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_alarm_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_alarm_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_alarm_label, 43, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_alarm_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_lacal_img
    ui->screen_lacal_img = lv_img_create(ui->screen);
    lv_obj_add_flag(ui->screen_lacal_img, LV_OBJ_FLAG_CLICKABLE);
    lv_img_set_src(ui->screen_lacal_img, &_lacal_alpha_48x48);
    lv_img_set_pivot(ui->screen_lacal_img, 50,50);
    lv_img_set_angle(ui->screen_lacal_img, 0);
    lv_obj_set_pos(ui->screen_lacal_img, 105, 195);
    lv_obj_set_size(ui->screen_lacal_img, 48, 48);

    //Write style for screen_lacal_img, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->screen_lacal_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->screen_lacal_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_lacal_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_lacal_img, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_weather_img
    ui->screen_weather_img = lv_img_create(ui->screen);
    lv_obj_add_flag(ui->screen_weather_img, LV_OBJ_FLAG_CLICKABLE);
#if LV_USE_GUIDER_SIMULATOR
    lv_img_set_src(ui->screen_weather_img, "E:\\sofeware\\GUI-Guider\\project\\project2\\import\\image\\0.png");
#else
    lv_img_set_src(ui->screen_weather_img,"0:/weather/0.png");
#endif
    lv_img_set_pivot(ui->screen_weather_img, 50,50);
    lv_img_set_angle(ui->screen_weather_img, 0);
    lv_obj_set_pos(ui->screen_weather_img, 105, 275);
    lv_obj_set_size(ui->screen_weather_img, 48, 48);

    //Write style for screen_weather_img, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->screen_weather_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->screen_weather_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_weather_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_weather_img, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_temhum_img
    ui->screen_temhum_img = lv_img_create(ui->screen);
    lv_obj_add_flag(ui->screen_temhum_img, LV_OBJ_FLAG_CLICKABLE);
    lv_img_set_src(ui->screen_temhum_img, &_tem_alpha_48x48);
    lv_img_set_pivot(ui->screen_temhum_img, 50,50);
    lv_img_set_angle(ui->screen_temhum_img, 0);
    lv_obj_set_pos(ui->screen_temhum_img, 105, 354);
    lv_obj_set_size(ui->screen_temhum_img, 48, 48);

    //Write style for screen_temhum_img, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->screen_temhum_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->screen_temhum_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_temhum_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_temhum_img, true, LV_PART_MAIN|LV_STATE_DEFAULT);

 
    ui->screen_weather_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_weather_label, "天气:晴");
    lv_label_set_long_mode(ui->screen_weather_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_weather_label, 190, 285);
    lv_obj_set_size(ui->screen_weather_label, 130, 20);

    //Write style for screen_weather_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_weather_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_weather_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_weather_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_weather_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_weather_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_lacal_label
    ui->screen_lacal_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_lacal_label, "地点：南昌");
    lv_label_set_long_mode(ui->screen_lacal_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_lacal_label, 80, 180);
    lv_obj_set_size(ui->screen_lacal_label, 320, 230);

    //Write style for screen_lacal_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_lacal_label, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_lacal_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_lacal_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_lacal_label, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_lacal_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_lacal_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_lacal_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_lacal_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_lacal_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_lacal_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_lacal_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_lacal_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_lacal_label, 30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_lacal_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_lacal_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_lacal_label, 25, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_lacal_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_tem_label
    ui->screen_tem_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_tem_label, "温度：00℃");
    lv_label_set_long_mode(ui->screen_tem_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_tem_label, 190, 368);
    lv_obj_set_size(ui->screen_tem_label, 130, 20);

    //Write style for screen_tem_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_tem_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_tem_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_tem_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_tem_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_tem_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_heart_img
    ui->screen_heart_img = lv_img_create(ui->screen);
    lv_obj_add_flag(ui->screen_heart_img, LV_OBJ_FLAG_CLICKABLE);
    lv_img_set_src(ui->screen_heart_img, &_main_heart_alpha_64x64);
    lv_img_set_pivot(ui->screen_heart_img, 50,50);
    lv_img_set_angle(ui->screen_heart_img, 0);
    lv_obj_set_pos(ui->screen_heart_img, 523, 185);
    lv_obj_set_size(ui->screen_heart_img, 64, 64);

    //Write style for screen_heart_img, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->screen_heart_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->screen_heart_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_heart_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_heart_img, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_o2_img
    ui->screen_o2_img = lv_img_create(ui->screen);
    lv_obj_add_flag(ui->screen_o2_img, LV_OBJ_FLAG_CLICKABLE);
    lv_img_set_src(ui->screen_o2_img, &_main_o2_alpha_64x64);
    lv_img_set_pivot(ui->screen_o2_img, 50,50);
    lv_img_set_angle(ui->screen_o2_img, 0);
    lv_obj_set_pos(ui->screen_o2_img, 663, 185);
    lv_obj_set_size(ui->screen_o2_img, 64, 64);

    //Write style for screen_o2_img, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->screen_o2_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->screen_o2_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_o2_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_o2_img, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_o2_label
    ui->screen_o2_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_o2_label, "00 %");
    lv_label_set_long_mode(ui->screen_o2_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_o2_label, 661, 252);
    lv_obj_set_size(ui->screen_o2_label, 72, 20);

    //Write style for screen_o2_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_o2_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_o2_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_o2_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_o2_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_o2_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_heart_label
    ui->screen_heart_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_heart_label, "100 bpm");
    lv_label_set_long_mode(ui->screen_heart_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_heart_label, 518, 252);
    lv_obj_set_size(ui->screen_heart_label, 76, 20);

    //Write style for screen_heart_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_heart_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_heart_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_heart_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_heart_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_heart_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_health_label
    ui->screen_health_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_health_label, "心率\n\n血氧");
    lv_label_set_long_mode(ui->screen_health_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_health_label, 415, 180);
    lv_obj_set_size(ui->screen_health_label, 330, 105);

    //Write style for screen_health_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_health_label, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_health_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_health_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_health_label, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_health_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_health_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_health_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_health_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_health_label, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_health_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_health_label, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_health_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_health_label, 20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_health_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_health_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_health_label, 25, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_health_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_env_imgbtn
    ui->screen_env_imgbtn = lv_imgbtn_create(ui->screen);
    lv_obj_add_flag(ui->screen_env_imgbtn, LV_OBJ_FLAG_CHECKABLE);
    lv_imgbtn_set_src(ui->screen_env_imgbtn, LV_IMGBTN_STATE_RELEASED, NULL, &_environment_alpha_64x64, NULL);
    ui->screen_env_imgbtn_label = lv_label_create(ui->screen_env_imgbtn);
    lv_label_set_text(ui->screen_env_imgbtn_label, "");
    lv_label_set_long_mode(ui->screen_env_imgbtn_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_env_imgbtn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_env_imgbtn, 0, LV_STATE_DEFAULT);
    lv_obj_set_pos(ui->screen_env_imgbtn, 433, 310);
    lv_obj_set_size(ui->screen_env_imgbtn, 64, 64);

    //Write style for screen_env_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_env_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_env_imgbtn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_env_imgbtn, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_env_imgbtn, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_env_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_env_imgbtn, true, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_env_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_env_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_img_recolor_opa(ui->screen_env_imgbtn, 38, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_recolor(ui->screen_env_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_opa(ui->screen_env_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_env_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_env_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_env_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_env_imgbtn, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_env_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_img_recolor_opa(ui->screen_env_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_img_opa(ui->screen_env_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_env_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_env_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_env_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_env_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_env_imgbtn, Part: LV_PART_MAIN, State: LV_IMGBTN_STATE_RELEASED.
    lv_obj_set_style_img_recolor_opa(ui->screen_env_imgbtn, 0, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);
    lv_obj_set_style_img_opa(ui->screen_env_imgbtn, 255, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);

    //Write codes screen_env_label
    ui->screen_env_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_env_label, "环境监测");
    lv_label_set_long_mode(ui->screen_env_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_env_label, 415, 305);
    lv_obj_set_size(ui->screen_env_label, 100, 105);

    //Write style for screen_env_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_env_label, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_env_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_env_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_env_label, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_env_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_env_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_env_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_env_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_env_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_env_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_env_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_env_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_env_label, 75, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_env_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_env_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_env_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_env_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_imgbtn
    ui->screen_music_imgbtn = lv_imgbtn_create(ui->screen);
    lv_obj_add_flag(ui->screen_music_imgbtn, LV_OBJ_FLAG_CHECKABLE);
    lv_imgbtn_set_src(ui->screen_music_imgbtn, LV_IMGBTN_STATE_RELEASED, NULL, &_music_alpha_64x64, NULL);
    ui->screen_music_imgbtn_label = lv_label_create(ui->screen_music_imgbtn);
    lv_label_set_text(ui->screen_music_imgbtn_label, "");
    lv_label_set_long_mode(ui->screen_music_imgbtn_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_imgbtn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_imgbtn, 0, LV_STATE_DEFAULT);
    lv_obj_set_pos(ui->screen_music_imgbtn, 548, 310);
    lv_obj_set_size(ui->screen_music_imgbtn, 64, 64);

    //Write style for screen_music_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_music_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_imgbtn, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_music_imgbtn, true, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_img_recolor_opa(ui->screen_music_imgbtn, 38, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_recolor(ui->screen_music_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_opa(ui->screen_music_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_music_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_img_recolor_opa(ui->screen_music_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_img_opa(ui->screen_music_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_music_imgbtn, Part: LV_PART_MAIN, State: LV_IMGBTN_STATE_RELEASED.
    lv_obj_set_style_img_recolor_opa(ui->screen_music_imgbtn, 0, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);
    lv_obj_set_style_img_opa(ui->screen_music_imgbtn, 255, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);

    //Write codes screen_setting_imgbtn
    ui->screen_setting_imgbtn = lv_imgbtn_create(ui->screen);
    lv_obj_add_flag(ui->screen_setting_imgbtn, LV_OBJ_FLAG_CHECKABLE);
    lv_imgbtn_set_src(ui->screen_setting_imgbtn, LV_IMGBTN_STATE_RELEASED, NULL, &_setting_alpha_64x64, NULL);
    ui->screen_setting_imgbtn_label = lv_label_create(ui->screen_setting_imgbtn);
    lv_label_set_text(ui->screen_setting_imgbtn_label, "");
    lv_label_set_long_mode(ui->screen_setting_imgbtn_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_setting_imgbtn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_setting_imgbtn, 0, LV_STATE_DEFAULT);
    lv_obj_set_pos(ui->screen_setting_imgbtn, 663, 310);
    lv_obj_set_size(ui->screen_setting_imgbtn, 64, 64);

    //Write style for screen_setting_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_setting_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_setting_imgbtn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_setting_imgbtn, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_setting_imgbtn, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_setting_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_setting_imgbtn, true, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_setting_imgbtn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_setting_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_img_recolor_opa(ui->screen_setting_imgbtn, 38, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_recolor(ui->screen_setting_imgbtn, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_img_opa(ui->screen_setting_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_setting_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_setting_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_setting_imgbtn, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_setting_imgbtn, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_setting_imgbtn, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_img_recolor_opa(ui->screen_setting_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_img_opa(ui->screen_setting_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_setting_imgbtn, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_setting_imgbtn, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_setting_imgbtn, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_setting_imgbtn, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_setting_imgbtn, Part: LV_PART_MAIN, State: LV_IMGBTN_STATE_RELEASED.
    lv_obj_set_style_img_recolor_opa(ui->screen_setting_imgbtn, 0, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);
    lv_obj_set_style_img_opa(ui->screen_setting_imgbtn, 255, LV_PART_MAIN|LV_IMGBTN_STATE_RELEASED);

    //Write codes screen_music_label
    ui->screen_music_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_music_label, "音乐");
    lv_label_set_long_mode(ui->screen_music_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_music_label, 530, 305);
    lv_obj_set_size(ui->screen_music_label, 100, 105);

    //Write style for screen_music_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_label, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_music_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_music_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_music_label, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_music_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_music_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_label, 75, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_setting_label
    ui->screen_setting_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->screen_setting_label, "设置");
    lv_label_set_long_mode(ui->screen_setting_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_setting_label, 645, 305);
    lv_obj_set_size(ui->screen_setting_label, 100, 105);

    //Write style for screen_setting_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_setting_label, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_setting_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_setting_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_setting_label, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_setting_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_setting_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_setting_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_setting_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_setting_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_setting_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_setting_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_setting_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_setting_label, 75, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_setting_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_setting_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_setting_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_setting_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_timeset_cont
    ui->screen_timeset_cont = lv_obj_create(ui->screen);
    lv_obj_set_pos(ui->screen_timeset_cont, 150, 60);
    lv_obj_set_size(ui->screen_timeset_cont, 470, 260);
    lv_obj_set_scrollbar_mode(ui->screen_timeset_cont, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(ui->screen_timeset_cont, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui->screen_timeset_cont, LV_OBJ_FLAG_HIDDEN);

    //Write style for screen_timeset_cont, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_timeset_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_timeset_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_timeset_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_timeset_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_timeset_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_timeset_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_timeset_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_timeset_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_timeset_win
    ui->screen_timeset_win = lv_win_create(ui->screen_timeset_cont, 40);
    lv_obj_t * screen_timeset_win_title = lv_win_add_title(ui->screen_timeset_win, "Time Setting");
    ui->screen_timeset_win_item0 = lv_win_add_btn(ui->screen_timeset_win, LV_SYMBOL_CLOSE, 40);
    lv_obj_t *screen_timeset_win_label = lv_label_create(lv_win_get_content(ui->screen_timeset_win));
    lv_label_set_text(screen_timeset_win_label, "");
    lv_obj_set_scrollbar_mode(lv_win_get_content(ui->screen_timeset_win), LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_pos(ui->screen_timeset_win, 0, 0);
    lv_obj_set_size(ui->screen_timeset_win, 470, 260);
    lv_obj_set_scrollbar_mode(ui->screen_timeset_win, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_timeset_win, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_timeset_win, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_timeset_win, lv_color_hex(0xeeeef6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_timeset_win, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(ui->screen_timeset_win, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_timeset_win, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_timeset_win_extra_content_main_default
    static lv_style_t style_screen_timeset_win_extra_content_main_default;
    ui_init_style(&style_screen_timeset_win_extra_content_main_default);

    lv_style_set_bg_opa(&style_screen_timeset_win_extra_content_main_default, 255);
    lv_style_set_bg_color(&style_screen_timeset_win_extra_content_main_default, lv_color_hex(0xeeeef6));
    lv_style_set_bg_grad_dir(&style_screen_timeset_win_extra_content_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_text_color(&style_screen_timeset_win_extra_content_main_default, lv_color_hex(0x393c41));
    lv_style_set_text_font(&style_screen_timeset_win_extra_content_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_timeset_win_extra_content_main_default, 255);
    lv_style_set_text_letter_space(&style_screen_timeset_win_extra_content_main_default, 0);
    lv_style_set_text_line_space(&style_screen_timeset_win_extra_content_main_default, 2);
    lv_obj_add_style(lv_win_get_content(ui->screen_timeset_win), &style_screen_timeset_win_extra_content_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_timeset_win_extra_header_main_default
    static lv_style_t style_screen_timeset_win_extra_header_main_default;
    ui_init_style(&style_screen_timeset_win_extra_header_main_default);

    lv_style_set_bg_opa(&style_screen_timeset_win_extra_header_main_default, 255);
    lv_style_set_bg_color(&style_screen_timeset_win_extra_header_main_default, lv_color_hex(0xe6e6e6));
    lv_style_set_bg_grad_dir(&style_screen_timeset_win_extra_header_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_text_color(&style_screen_timeset_win_extra_header_main_default, lv_color_hex(0x393c41));
    lv_style_set_text_font(&style_screen_timeset_win_extra_header_main_default, &lv_font_montserratMedium_18);
    lv_style_set_text_opa(&style_screen_timeset_win_extra_header_main_default, 255);
    lv_style_set_text_letter_space(&style_screen_timeset_win_extra_header_main_default, 0);
    lv_style_set_text_line_space(&style_screen_timeset_win_extra_header_main_default, 2);
    lv_style_set_pad_top(&style_screen_timeset_win_extra_header_main_default, 5);
    lv_style_set_pad_right(&style_screen_timeset_win_extra_header_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_timeset_win_extra_header_main_default, 5);
    lv_style_set_pad_left(&style_screen_timeset_win_extra_header_main_default, 5);
    lv_style_set_pad_column(&style_screen_timeset_win_extra_header_main_default, 5);
    lv_obj_add_style(lv_win_get_header(ui->screen_timeset_win), &style_screen_timeset_win_extra_header_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_timeset_win_extra_btns_main_default
    static lv_style_t style_screen_timeset_win_extra_btns_main_default;
    ui_init_style(&style_screen_timeset_win_extra_btns_main_default);

    lv_style_set_radius(&style_screen_timeset_win_extra_btns_main_default, 8);
    lv_style_set_border_width(&style_screen_timeset_win_extra_btns_main_default, 0);
    lv_style_set_bg_opa(&style_screen_timeset_win_extra_btns_main_default, 255);
    lv_style_set_bg_color(&style_screen_timeset_win_extra_btns_main_default, lv_color_hex(0x2195f6));
    lv_style_set_bg_grad_dir(&style_screen_timeset_win_extra_btns_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_shadow_width(&style_screen_timeset_win_extra_btns_main_default, 0);
    lv_obj_add_style(ui->screen_timeset_win_item0, &style_screen_timeset_win_extra_btns_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_ta_1
    ui->screen_ta_1 = lv_textarea_create(ui->screen_timeset_cont);
    lv_textarea_set_text(ui->screen_ta_1, "");
    lv_textarea_set_placeholder_text(ui->screen_ta_1, "");
    lv_textarea_set_password_bullet(ui->screen_ta_1, "*");
    lv_textarea_set_password_mode(ui->screen_ta_1, false);
    lv_textarea_set_one_line(ui->screen_ta_1, false);
    lv_textarea_set_accepted_chars(ui->screen_ta_1, "");
    lv_textarea_set_max_length(ui->screen_ta_1, 4);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_ta_1, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_ta_1, 20, 60);
    lv_obj_set_size(ui->screen_ta_1, 90, 50);

    //Write style for screen_ta_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_ta_1, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_ta_1, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_ta_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_ta_1, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_ta_1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_ta_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_1, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_1, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_ta_1, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_ta_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_ta_1, lv_color_hex(0xe6e6e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_ta_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_ta_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_ta_1, 12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_ta_1, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_ta_1, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_1, 10, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_ta_1, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_ta_1, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_1, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_1, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_1, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_ta_2
    ui->screen_ta_2 = lv_textarea_create(ui->screen_timeset_cont);
    lv_textarea_set_text(ui->screen_ta_2, "");
    lv_textarea_set_placeholder_text(ui->screen_ta_2, "");
    lv_textarea_set_password_bullet(ui->screen_ta_2, "*");
    lv_textarea_set_password_mode(ui->screen_ta_2, false);
    lv_textarea_set_one_line(ui->screen_ta_2, false);
    lv_textarea_set_accepted_chars(ui->screen_ta_2, "");
    lv_textarea_set_max_length(ui->screen_ta_2, 2);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_ta_2, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_ta_2, 140, 60);
    lv_obj_set_size(ui->screen_ta_2, 90, 50);

    //Write style for screen_ta_2, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_ta_2, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_ta_2, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_ta_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_ta_2, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_ta_2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_ta_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_2, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_2, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_ta_2, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_ta_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_ta_2, lv_color_hex(0xe6e6e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_ta_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_ta_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_ta_2, 12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_ta_2, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_ta_2, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_2, 10, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_ta_2, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_ta_2, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_2, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_2, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_2, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_ta_3
    ui->screen_ta_3 = lv_textarea_create(ui->screen_timeset_cont);
    lv_textarea_set_text(ui->screen_ta_3, "");
    lv_textarea_set_placeholder_text(ui->screen_ta_3, "");
    lv_textarea_set_password_bullet(ui->screen_ta_3, "*");
    lv_textarea_set_password_mode(ui->screen_ta_3, false);
    lv_textarea_set_one_line(ui->screen_ta_3, false);
    lv_textarea_set_accepted_chars(ui->screen_ta_3, "");
    lv_textarea_set_max_length(ui->screen_ta_3, 2);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_ta_3, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_ta_3, 260, 60);
    lv_obj_set_size(ui->screen_ta_3, 90, 50);

    //Write style for screen_ta_3, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_ta_3, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_ta_3, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_ta_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_ta_3, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_ta_3, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_ta_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_3, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_3, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_ta_3, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_ta_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_ta_3, lv_color_hex(0xe6e6e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_ta_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_ta_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_ta_3, 12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_ta_3, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_ta_3, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_3, 10, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_ta_3, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_ta_3, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_3, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_3, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_3, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_ta_4
    ui->screen_ta_4 = lv_textarea_create(ui->screen_timeset_cont);
    lv_textarea_set_text(ui->screen_ta_4, "");
    lv_textarea_set_placeholder_text(ui->screen_ta_4, "");
    lv_textarea_set_password_bullet(ui->screen_ta_4, "*");
    lv_textarea_set_password_mode(ui->screen_ta_4, false);
    lv_textarea_set_one_line(ui->screen_ta_4, false);
    lv_textarea_set_accepted_chars(ui->screen_ta_4, "");
    lv_textarea_set_max_length(ui->screen_ta_4, 2);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_ta_4, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_ta_4, 20, 140);
    lv_obj_set_size(ui->screen_ta_4, 90, 50);

    //Write style for screen_ta_4, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_ta_4, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_ta_4, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_ta_4, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_ta_4, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_ta_4, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_ta_4, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_4, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_4, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_ta_4, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_ta_4, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_ta_4, lv_color_hex(0xe6e6e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_ta_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_ta_4, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_ta_4, 12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_ta_4, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_ta_4, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_4, 10, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_ta_4, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_ta_4, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_4, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_4, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_4, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_ta_5
    ui->screen_ta_5 = lv_textarea_create(ui->screen_timeset_cont);
    lv_textarea_set_text(ui->screen_ta_5, "");
    lv_textarea_set_placeholder_text(ui->screen_ta_5, "");
    lv_textarea_set_password_bullet(ui->screen_ta_5, "*");
    lv_textarea_set_password_mode(ui->screen_ta_5, false);
    lv_textarea_set_one_line(ui->screen_ta_5, false);
    lv_textarea_set_accepted_chars(ui->screen_ta_5, "");
    lv_textarea_set_max_length(ui->screen_ta_5, 2);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_ta_5, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_ta_5, 140, 140);
    lv_obj_set_size(ui->screen_ta_5, 90, 50);

    //Write style for screen_ta_5, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_ta_5, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_ta_5, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_ta_5, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_ta_5, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_ta_5, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_ta_5, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_5, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_5, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_ta_5, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_ta_5, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_ta_5, lv_color_hex(0xe6e6e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_ta_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_ta_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_ta_5, 12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_ta_5, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_ta_5, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_5, 10, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_ta_5, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_ta_5, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_ta_5, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_ta_5, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_ta_5, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_alarm_cont
    ui->screen_alarm_cont = lv_obj_create(ui->screen);
    lv_obj_set_pos(ui->screen_alarm_cont, 150, 60);
    lv_obj_set_size(ui->screen_alarm_cont, 470, 260);
    lv_obj_set_scrollbar_mode(ui->screen_alarm_cont, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(ui->screen_alarm_cont, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui->screen_alarm_cont, LV_OBJ_FLAG_HIDDEN);

    //Write style for screen_alarm_cont, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_alarm_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_alarm_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_alarm_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_alarm_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_alarm_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_alarm_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_alarm_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_alarm_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_alarm_win
    ui->screen_alarm_win = lv_win_create(ui->screen_alarm_cont, 40);
    lv_obj_t * screen_alarm_win_title = lv_win_add_title(ui->screen_alarm_win, "Alarm Setting");
    ui->screen_alarm_win_item0 = lv_win_add_btn(ui->screen_alarm_win, LV_SYMBOL_CLOSE, 40);
    lv_obj_t *screen_alarm_win_label = lv_label_create(lv_win_get_content(ui->screen_alarm_win));
    lv_label_set_text(screen_alarm_win_label, "");
    lv_obj_set_scrollbar_mode(lv_win_get_content(ui->screen_alarm_win), LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_pos(ui->screen_alarm_win, 0, 0);
    lv_obj_set_size(ui->screen_alarm_win, 470, 260);
    lv_obj_set_scrollbar_mode(ui->screen_alarm_win, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_alarm_win, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_alarm_win, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_alarm_win, lv_color_hex(0xeeeef6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_alarm_win, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(ui->screen_alarm_win, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_alarm_win, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_alarm_win_extra_content_main_default
    static lv_style_t style_screen_alarm_win_extra_content_main_default;
    ui_init_style(&style_screen_alarm_win_extra_content_main_default);

    lv_style_set_bg_opa(&style_screen_alarm_win_extra_content_main_default, 255);
    lv_style_set_bg_color(&style_screen_alarm_win_extra_content_main_default, lv_color_hex(0xeeeef6));
    lv_style_set_bg_grad_dir(&style_screen_alarm_win_extra_content_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_text_color(&style_screen_alarm_win_extra_content_main_default, lv_color_hex(0x393c41));
    lv_style_set_text_font(&style_screen_alarm_win_extra_content_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_alarm_win_extra_content_main_default, 255);
    lv_style_set_text_letter_space(&style_screen_alarm_win_extra_content_main_default, 0);
    lv_style_set_text_line_space(&style_screen_alarm_win_extra_content_main_default, 2);
    lv_obj_add_style(lv_win_get_content(ui->screen_alarm_win), &style_screen_alarm_win_extra_content_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_alarm_win_extra_header_main_default
    static lv_style_t style_screen_alarm_win_extra_header_main_default;
    ui_init_style(&style_screen_alarm_win_extra_header_main_default);

    lv_style_set_bg_opa(&style_screen_alarm_win_extra_header_main_default, 255);
    lv_style_set_bg_color(&style_screen_alarm_win_extra_header_main_default, lv_color_hex(0xe6e6e6));
    lv_style_set_bg_grad_dir(&style_screen_alarm_win_extra_header_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_text_color(&style_screen_alarm_win_extra_header_main_default, lv_color_hex(0x393c41));
    lv_style_set_text_font(&style_screen_alarm_win_extra_header_main_default, &lv_font_montserratMedium_18);
    lv_style_set_text_opa(&style_screen_alarm_win_extra_header_main_default, 255);
    lv_style_set_text_letter_space(&style_screen_alarm_win_extra_header_main_default, 0);
    lv_style_set_text_line_space(&style_screen_alarm_win_extra_header_main_default, 2);
    lv_style_set_pad_top(&style_screen_alarm_win_extra_header_main_default, 5);
    lv_style_set_pad_right(&style_screen_alarm_win_extra_header_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_alarm_win_extra_header_main_default, 5);
    lv_style_set_pad_left(&style_screen_alarm_win_extra_header_main_default, 5);
    lv_style_set_pad_column(&style_screen_alarm_win_extra_header_main_default, 5);
    lv_obj_add_style(lv_win_get_header(ui->screen_alarm_win), &style_screen_alarm_win_extra_header_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_alarm_win_extra_btns_main_default
    static lv_style_t style_screen_alarm_win_extra_btns_main_default;
    ui_init_style(&style_screen_alarm_win_extra_btns_main_default);

    lv_style_set_radius(&style_screen_alarm_win_extra_btns_main_default, 8);
    lv_style_set_border_width(&style_screen_alarm_win_extra_btns_main_default, 0);
    lv_style_set_bg_opa(&style_screen_alarm_win_extra_btns_main_default, 255);
    lv_style_set_bg_color(&style_screen_alarm_win_extra_btns_main_default, lv_color_hex(0x2195f6));
    lv_style_set_bg_grad_dir(&style_screen_alarm_win_extra_btns_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_shadow_width(&style_screen_alarm_win_extra_btns_main_default, 0);
    lv_obj_add_style(ui->screen_alarm_win_item0, &style_screen_alarm_win_extra_btns_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_alarm_hour_label
    ui->screen_alarm_hour_label = lv_label_create(ui->screen_alarm_cont);
    lv_label_set_text(ui->screen_alarm_hour_label, "HOUR");
    lv_label_set_long_mode(ui->screen_alarm_hour_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_alarm_hour_label, 90, 70);
    lv_obj_set_size(ui->screen_alarm_hour_label, 100, 30);

    //Write style for screen_alarm_hour_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_alarm_hour_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_alarm_hour_label, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_alarm_hour_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_alarm_hour_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_alarm_hour_label, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_alarm_hour_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_alarm_min_label
    ui->screen_alarm_min_label = lv_label_create(ui->screen_alarm_cont);
    lv_label_set_text(ui->screen_alarm_min_label, "MINUTE");
    lv_label_set_long_mode(ui->screen_alarm_min_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_alarm_min_label, 260, 70);
    lv_obj_set_size(ui->screen_alarm_min_label, 100, 30);

    //Write style for screen_alarm_min_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_alarm_min_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_alarm_min_label, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_alarm_min_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_alarm_min_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_alarm_min_label, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_alarm_min_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_hour_roller
    ui->screen_hour_roller = lv_roller_create(ui->screen_alarm_cont);
    lv_roller_set_options(ui->screen_hour_roller, "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23", LV_ROLLER_MODE_INFINITE);
    lv_obj_set_pos(ui->screen_hour_roller, 90, 110);
    lv_obj_set_width(ui->screen_hour_roller, 100);

    //Write style for screen_hour_roller, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_radius(ui->screen_hour_roller, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_hour_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_hour_roller, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_hour_roller, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_hour_roller, lv_color_hex(0x333333), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_hour_roller, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_hour_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_hour_roller, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_hour_roller, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_hour_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_hour_roller, lv_color_hex(0xe6e6e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_hour_roller, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_hour_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_hour_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_hour_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_hour_roller, Part: LV_PART_SELECTED, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_hour_roller, 255, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_hour_roller, lv_color_hex(0x2195f6), LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_hour_roller, LV_GRAD_DIR_NONE, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_hour_roller, lv_color_hex(0xFFFFFF), LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_hour_roller, &lv_font_montserratMedium_18, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_hour_roller, 255, LV_PART_SELECTED|LV_STATE_DEFAULT);

    lv_roller_set_visible_row_count(ui->screen_hour_roller, 3);
    //Write codes screen_minute_roller
    ui->screen_minute_roller = lv_roller_create(ui->screen_alarm_cont);
    lv_roller_set_options(ui->screen_minute_roller, "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31\n32\n33\n34\n35\n36\n37\n38\n39\n40\n41\n42\n43\n44\n45\n46\n47\n48\n49\n50\n51\n52\n53\n54\n55\n56\n57\n58\n59", LV_ROLLER_MODE_INFINITE);
    lv_obj_set_pos(ui->screen_minute_roller, 260, 110);
    lv_obj_set_width(ui->screen_minute_roller, 100);

    //Write style for screen_minute_roller, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_radius(ui->screen_minute_roller, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_minute_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_minute_roller, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_minute_roller, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_minute_roller, lv_color_hex(0x333333), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_minute_roller, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_minute_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_minute_roller, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_minute_roller, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_minute_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_minute_roller, lv_color_hex(0xe6e6e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_minute_roller, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_minute_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_minute_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_minute_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_minute_roller, Part: LV_PART_SELECTED, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_minute_roller, 255, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_minute_roller, lv_color_hex(0x2195f6), LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_minute_roller, LV_GRAD_DIR_NONE, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_minute_roller, lv_color_hex(0xFFFFFF), LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_minute_roller, &lv_font_montserratMedium_18, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_minute_roller, 255, LV_PART_SELECTED|LV_STATE_DEFAULT);

    lv_roller_set_visible_row_count(ui->screen_minute_roller, 3);
    //Write codes screen_calendar_cont
    ui->screen_calendar_cont = lv_obj_create(ui->screen);
    lv_obj_set_pos(ui->screen_calendar_cont, 450, 60);
    lv_obj_set_size(ui->screen_calendar_cont, 350, 280);
    lv_obj_set_scrollbar_mode(ui->screen_calendar_cont, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(ui->screen_calendar_cont, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui->screen_calendar_cont, LV_OBJ_FLAG_HIDDEN);

    //Write style for screen_calendar_cont, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_calendar_cont, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_calendar_cont, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_calendar_cont, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_calendar_cont, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_calendar_cont, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_calendar_cont, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_calendar_cont, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_calendar_cont, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_calendar_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_calendar_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_calendar_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_calendar_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_calendar_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_calendar_1
    ui->screen_calendar_1 = lv_calendar_create(ui->screen_calendar_cont);
    screen_calendar_1_today.year = YEAR+2000;
    screen_calendar_1_today.month = MONTH;
    screen_calendar_1_today.day = DATE;
    lv_calendar_set_today_date(ui->screen_calendar_1, screen_calendar_1_today.year, screen_calendar_1_today.month, screen_calendar_1_today.day);
    lv_calendar_set_showed_date(ui->screen_calendar_1, screen_calendar_1_today.year, screen_calendar_1_today.month);
    screen_calendar_1_highlihted_days[0].year = YEAR+2000;
    screen_calendar_1_highlihted_days[0].month = MONTH;
    screen_calendar_1_highlihted_days[0].day = DATE;
    lv_calendar_set_highlighted_dates(ui->screen_calendar_1, screen_calendar_1_highlihted_days, 1);
    lv_obj_t *screen_calendar_1_header = lv_calendar_header_arrow_create(ui->screen_calendar_1);
    lv_calendar_t *screen_calendar_1 = (lv_calendar_t *)ui->screen_calendar_1;
    lv_obj_add_event_cb(screen_calendar_1->btnm, screen_calendar_1_draw_part_begin_event_cb, LV_EVENT_DRAW_PART_BEGIN, NULL);
    lv_obj_add_event_cb(ui->screen_calendar_1, screen_calendar_1_event_handler, LV_EVENT_ALL, NULL);
    lv_obj_set_pos(ui->screen_calendar_1, 10, 30);
    lv_obj_set_size(ui->screen_calendar_1, 330, 240);

    //Write style state: LV_STATE_DEFAULT for &style_screen_calendar_1_main_main_default
    static lv_style_t style_screen_calendar_1_main_main_default;
    ui_init_style(&style_screen_calendar_1_main_main_default);

    lv_style_set_border_width(&style_screen_calendar_1_main_main_default, 1);
    lv_style_set_border_opa(&style_screen_calendar_1_main_main_default, 255);
    lv_style_set_border_color(&style_screen_calendar_1_main_main_default, lv_color_hex(0xc0c0c0));
    lv_style_set_border_side(&style_screen_calendar_1_main_main_default, LV_BORDER_SIDE_FULL);
    lv_style_set_bg_opa(&style_screen_calendar_1_main_main_default, 255);
    lv_style_set_bg_color(&style_screen_calendar_1_main_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_calendar_1_main_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_shadow_width(&style_screen_calendar_1_main_main_default, 0);
    lv_style_set_radius(&style_screen_calendar_1_main_main_default, 10);
    lv_obj_add_style(ui->screen_calendar_1, &style_screen_calendar_1_main_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_calendar_1_extra_header_main_default
    static lv_style_t style_screen_calendar_1_extra_header_main_default;
    ui_init_style(&style_screen_calendar_1_extra_header_main_default);

    lv_style_set_text_color(&style_screen_calendar_1_extra_header_main_default, lv_color_hex(0x000000));
    lv_style_set_text_font(&style_screen_calendar_1_extra_header_main_default, &lv_font_montserratMedium_18);
    lv_style_set_text_opa(&style_screen_calendar_1_extra_header_main_default, 255);
    lv_style_set_bg_opa(&style_screen_calendar_1_extra_header_main_default, 255);
    lv_style_set_bg_color(&style_screen_calendar_1_extra_header_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_calendar_1_extra_header_main_default, LV_GRAD_DIR_NONE);
    lv_obj_add_style(screen_calendar_1_header, &style_screen_calendar_1_extra_header_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_calendar_1_main_items_default
    static lv_style_t style_screen_calendar_1_main_items_default;
    ui_init_style(&style_screen_calendar_1_main_items_default);

    lv_style_set_bg_opa(&style_screen_calendar_1_main_items_default, 0);
    lv_style_set_border_width(&style_screen_calendar_1_main_items_default, 1);
    lv_style_set_border_opa(&style_screen_calendar_1_main_items_default, 255);
    lv_style_set_border_color(&style_screen_calendar_1_main_items_default, lv_color_hex(0xc0c0c0));
    lv_style_set_border_side(&style_screen_calendar_1_main_items_default, LV_BORDER_SIDE_FULL);
    lv_style_set_text_color(&style_screen_calendar_1_main_items_default, lv_color_hex(0x0D3055));
    lv_style_set_text_font(&style_screen_calendar_1_main_items_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_calendar_1_main_items_default, 255);
    lv_obj_add_style(lv_calendar_get_btnmatrix(ui->screen_calendar_1), &style_screen_calendar_1_main_items_default, LV_PART_ITEMS|LV_STATE_DEFAULT);

    //Write codes screen_calendar_return
    ui->screen_calendar_return = lv_label_create(ui->screen_calendar_cont);
    lv_label_set_text(ui->screen_calendar_return, "" LV_SYMBOL_LEFT " ");
    lv_label_set_long_mode(ui->screen_calendar_return, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_calendar_return, 2, 0);
    lv_obj_set_size(ui->screen_calendar_return, 25, 25);
    lv_obj_add_flag(ui->screen_calendar_return, LV_OBJ_FLAG_CLICKABLE);

    //Write style for screen_calendar_return, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_calendar_return, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_calendar_return, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_calendar_return, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_calendar_return, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_calendar_return, 3, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_calendar_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_env_cont
    ui->screen_env_cont = lv_obj_create(ui->screen);
    lv_obj_set_pos(ui->screen_env_cont, 240, 240);
    lv_obj_set_size(ui->screen_env_cont, 320, 240);
    lv_obj_set_scrollbar_mode(ui->screen_env_cont, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(ui->screen_env_cont, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui->screen_env_cont, LV_OBJ_FLAG_HIDDEN);

    //Write style for screen_env_cont, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_env_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_env_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_env_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_env_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_env_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_env_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_env_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_env_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_env_win
    ui->screen_env_win = lv_win_create(ui->screen_env_cont, 30);
    lv_obj_t * screen_env_win_title = lv_win_add_title(ui->screen_env_win, "ENV");
    ui->screen_env_win_item0 = lv_win_add_btn(ui->screen_env_win, LV_SYMBOL_CLOSE, 40);
    lv_obj_t *screen_env_win_label = lv_label_create(lv_win_get_content(ui->screen_env_win));
    lv_label_set_text(screen_env_win_label, "");
    lv_obj_set_scrollbar_mode(lv_win_get_content(ui->screen_env_win), LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_pos(ui->screen_env_win, 0, 0);
    lv_obj_set_size(ui->screen_env_win, 320, 240);
    lv_obj_set_scrollbar_mode(ui->screen_env_win, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_env_win, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_env_win, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_env_win, lv_color_hex(0xeeeef6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_env_win, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(ui->screen_env_win, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_env_win, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_env_win_extra_content_main_default
    static lv_style_t style_screen_env_win_extra_content_main_default;
    ui_init_style(&style_screen_env_win_extra_content_main_default);

    lv_style_set_bg_opa(&style_screen_env_win_extra_content_main_default, 255);
    lv_style_set_bg_color(&style_screen_env_win_extra_content_main_default, lv_color_hex(0xeeeef6));
    lv_style_set_bg_grad_dir(&style_screen_env_win_extra_content_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_text_color(&style_screen_env_win_extra_content_main_default, lv_color_hex(0x393c41));
    lv_style_set_text_font(&style_screen_env_win_extra_content_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_env_win_extra_content_main_default, 255);
    lv_style_set_text_letter_space(&style_screen_env_win_extra_content_main_default, 0);
    lv_style_set_text_line_space(&style_screen_env_win_extra_content_main_default, 2);
    lv_obj_add_style(lv_win_get_content(ui->screen_env_win), &style_screen_env_win_extra_content_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_env_win_extra_header_main_default
    static lv_style_t style_screen_env_win_extra_header_main_default;
    ui_init_style(&style_screen_env_win_extra_header_main_default);

    lv_style_set_bg_opa(&style_screen_env_win_extra_header_main_default, 255);
    lv_style_set_bg_color(&style_screen_env_win_extra_header_main_default, lv_color_hex(0xe6e6e6));
    lv_style_set_bg_grad_dir(&style_screen_env_win_extra_header_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_text_color(&style_screen_env_win_extra_header_main_default, lv_color_hex(0x393c41));
    lv_style_set_text_font(&style_screen_env_win_extra_header_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_env_win_extra_header_main_default, 255);
    lv_style_set_text_letter_space(&style_screen_env_win_extra_header_main_default, 0);
    lv_style_set_text_line_space(&style_screen_env_win_extra_header_main_default, 2);
    lv_style_set_pad_top(&style_screen_env_win_extra_header_main_default, 5);
    lv_style_set_pad_right(&style_screen_env_win_extra_header_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_env_win_extra_header_main_default, 5);
    lv_style_set_pad_left(&style_screen_env_win_extra_header_main_default, 5);
    lv_style_set_pad_column(&style_screen_env_win_extra_header_main_default, 5);
    lv_obj_add_style(lv_win_get_header(ui->screen_env_win), &style_screen_env_win_extra_header_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_env_win_extra_btns_main_default
    static lv_style_t style_screen_env_win_extra_btns_main_default;
    ui_init_style(&style_screen_env_win_extra_btns_main_default);

    lv_style_set_radius(&style_screen_env_win_extra_btns_main_default, 10);
    lv_style_set_border_width(&style_screen_env_win_extra_btns_main_default, 0);
    lv_style_set_bg_opa(&style_screen_env_win_extra_btns_main_default, 255);
    lv_style_set_bg_color(&style_screen_env_win_extra_btns_main_default, lv_color_hex(0x2195f6));
    lv_style_set_bg_grad_dir(&style_screen_env_win_extra_btns_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_shadow_width(&style_screen_env_win_extra_btns_main_default, 0);
    lv_obj_add_style(ui->screen_env_win_item0, &style_screen_env_win_extra_btns_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_tem_labe
    ui->screen_tem_labe = lv_label_create(ui->screen_env_cont);
    lv_label_set_text(ui->screen_tem_labe, "温度：");
    lv_label_set_long_mode(ui->screen_tem_labe, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_tem_labe, 5, 50);
    lv_obj_set_size(ui->screen_tem_labe, 310, 78);

    //Write style for screen_tem_labe, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_tem_labe, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_tem_labe, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_tem_labe, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_tem_labe, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_tem_labe, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_tem_labe, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_tem_labe, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_tem_labe, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_tem_labe, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_tem_labe, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_tem_labe, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_tem_labe, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_tem_labe, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_tem_labe, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_tem_labe, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_tem_labe, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_tem_labe, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_temval_label
    ui->screen_temval_label = lv_label_create(ui->screen_env_cont);
    lv_label_set_text(ui->screen_temval_label, "27℃");
    lv_label_set_long_mode(ui->screen_temval_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_temval_label, 140, 55);
    lv_obj_set_size(ui->screen_temval_label, 70, 28);

    //Write style for screen_temval_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_temval_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_temval_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_temval_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_temval_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_temval_label, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_temval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_hum_label
    ui->screen_hum_label = lv_label_create(ui->screen_env_cont);
    lv_label_set_text(ui->screen_hum_label, "湿度：");
    lv_label_set_long_mode(ui->screen_hum_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_hum_label, 5, 88);
    lv_obj_set_size(ui->screen_hum_label, 70, 28);

    //Write style for screen_hum_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_hum_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_hum_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_hum_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_hum_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_hum_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_hum_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_hum_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_hum_label, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_hum_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_hum_label, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_hum_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_hum_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_hum_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_hum_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_humval_label
    ui->screen_humval_label = lv_label_create(ui->screen_env_cont);
    lv_label_set_text(ui->screen_humval_label, "100%");
    lv_label_set_long_mode(ui->screen_humval_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_humval_label, 140, 88);
    lv_obj_set_size(ui->screen_humval_label, 70, 28);

    //Write style for screen_humval_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_humval_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_humval_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_humval_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_humval_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_humval_label, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_humval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_air_5
    ui->screen_air_5 = lv_label_create(ui->screen_env_cont);
    lv_label_set_text(ui->screen_air_5, "空气质量：");
    lv_label_set_long_mode(ui->screen_air_5, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_air_5, 6, 145);
    lv_obj_set_size(ui->screen_air_5, 310, 84);

    //Write style for screen_air_5, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_air_5, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_air_5, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_air_5, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_air_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_air_5, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_air_5, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_air_5, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_air_5, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_air_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_air_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_air_5, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_air_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_air_5, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_air_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_air_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_air_5, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_air_5, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_airval_label
    ui->screen_airval_label = lv_label_create(ui->screen_env_cont);
    lv_label_set_text(ui->screen_airval_label, "良");
    lv_label_set_long_mode(ui->screen_airval_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_airval_label, 148, 157);
    lv_obj_set_size(ui->screen_airval_label, 50, 20);

    //Write style for screen_airval_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_airval_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_airval_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_airval_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_airval_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_airval_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_fire_label
    ui->screen_fire_label = lv_label_create(ui->screen_env_cont);
    lv_label_set_text(ui->screen_fire_label, "防火预警：");
    lv_label_set_long_mode(ui->screen_fire_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_fire_label, 16, 193);
    lv_obj_set_size(ui->screen_fire_label, 90, 28);

    //Write style for screen_fire_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_fire_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_fire_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_fire_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_fire_label, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_fire_label, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_fire_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_firval_sw
    ui->screen_firval_sw = lv_switch_create(ui->screen_env_cont);
    lv_obj_set_pos(ui->screen_firval_sw, 152, 192);
    lv_obj_set_size(ui->screen_firval_sw, 60, 27);

    //Write style for screen_firval_sw, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_firval_sw, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_firval_sw, lv_color_hex(0xe6e2e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_firval_sw, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_firval_sw, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_firval_sw, 20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_firval_sw, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_firval_sw, Part: LV_PART_INDICATOR, State: LV_STATE_CHECKED.
    lv_obj_set_style_bg_opa(ui->screen_firval_sw, 255, LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(ui->screen_firval_sw, lv_color_hex(0x2195f6), LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_bg_grad_dir(ui->screen_firval_sw, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_border_width(ui->screen_firval_sw, 0, LV_PART_INDICATOR|LV_STATE_CHECKED);

    //Write style for screen_firval_sw, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_firval_sw, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_firval_sw, lv_color_hex(0xffffff), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_firval_sw, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_firval_sw, 0, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_firval_sw, 10, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes screen_setting_cont
    ui->screen_setting_cont = lv_obj_create(ui->screen);
    lv_obj_set_pos(ui->screen_setting_cont, 0, 70);
    lv_obj_set_size(ui->screen_setting_cont, 310, 340);
    lv_obj_set_scrollbar_mode(ui->screen_setting_cont, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(ui->screen_setting_cont, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui->screen_setting_cont, LV_OBJ_FLAG_HIDDEN);

    //Write style for screen_setting_cont, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_setting_cont, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_setting_cont, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_setting_cont, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_setting_cont, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_setting_cont, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_setting_cont, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_setting_cont, lv_color_hex(0xe3e3e3), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_setting_cont, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_setting_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_setting_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_setting_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_setting_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_setting_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_wlan_label
    ui->screen_wlan_label = lv_label_create(ui->screen_setting_cont);
    lv_label_set_text(ui->screen_wlan_label, "WLAN");
    lv_label_set_long_mode(ui->screen_wlan_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_wlan_label, 15, 30);
    lv_obj_set_size(ui->screen_wlan_label, 280, 60);

    //Write style for screen_wlan_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_wlan_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_wlan_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_wlan_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_wlan_label, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_wlan_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_wlan_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_wlan_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_wlan_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_wlan_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_wlan_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_wlan_label, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_wlan_label, 22, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_wlan_label, 85, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_wlan_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_wlan_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_wlan_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_wlan_sw
    ui->screen_wlan_sw = lv_switch_create(ui->screen_setting_cont);
    lv_obj_set_pos(ui->screen_wlan_sw, 210, 50);
    lv_obj_set_size(ui->screen_wlan_sw, 60, 27);

	// 设置默认开启
	lv_obj_add_state(ui->screen_wlan_sw, LV_STATE_CHECKED);
	
    //Write style for screen_wlan_sw, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_wlan_sw, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_wlan_sw, lv_color_hex(0xe6e2e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_wlan_sw, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_wlan_sw, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_wlan_sw, 20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_wlan_sw, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_wlan_sw, Part: LV_PART_INDICATOR, State: LV_STATE_CHECKED.
    lv_obj_set_style_bg_opa(ui->screen_wlan_sw, 255, LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(ui->screen_wlan_sw, lv_color_hex(0x2195f6), LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_bg_grad_dir(ui->screen_wlan_sw, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_border_width(ui->screen_wlan_sw, 0, LV_PART_INDICATOR|LV_STATE_CHECKED);

    //Write style for screen_wlan_sw, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_wlan_sw, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_wlan_sw, lv_color_hex(0xffffff), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_wlan_sw, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_wlan_sw, 0, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_wlan_sw, 10, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes screen_wlan_symlabel
    ui->screen_wlan_symlabel = lv_label_create(ui->screen_setting_cont);
    lv_label_set_text(ui->screen_wlan_symlabel, "" LV_SYMBOL_WIFI " ");
    lv_label_set_long_mode(ui->screen_wlan_symlabel, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_wlan_symlabel, 20, 37);
    lv_obj_set_size(ui->screen_wlan_symlabel, 48, 48);

    //Write style for screen_wlan_symlabel, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_wlan_symlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_wlan_symlabel, 50, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_wlan_symlabel, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_wlan_symlabel, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_wlan_symlabel, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_wlan_symlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_wlan_symlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_wlan_symlabel, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_wlan_symlabel, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_wlan_symlabel, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_wlan_symlabel, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_wlan_symlabel, 13, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_wlan_symlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_wlan_symlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_wlan_symlabel, 13, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_wlan_symlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_timeauto_label
    ui->screen_timeauto_label = lv_label_create(ui->screen_setting_cont);
    lv_label_set_text(ui->screen_timeauto_label, "TIME_ATUO");
    lv_label_set_long_mode(ui->screen_timeauto_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_timeauto_label, 15, 100);
    lv_obj_set_size(ui->screen_timeauto_label, 280, 60);

    //Write style for screen_timeauto_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_timeauto_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_timeauto_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_timeauto_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_timeauto_label, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_timeauto_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_timeauto_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_timeauto_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_timeauto_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_timeauto_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_timeauto_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_timeauto_label, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_timeauto_label, 22, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_timeauto_label, 50, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_timeauto_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_timeauto_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_timeauto_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_timeauto_img
    ui->screen_timeauto_img = lv_img_create(ui->screen_setting_cont);
    lv_obj_add_flag(ui->screen_timeauto_img, LV_OBJ_FLAG_CLICKABLE);
    lv_img_set_src(ui->screen_timeauto_img, &_time_alpha_48x48);
    lv_img_set_pivot(ui->screen_timeauto_img, 50,50);
    lv_img_set_angle(ui->screen_timeauto_img, 0);
    lv_obj_set_pos(ui->screen_timeauto_img, 20, 106);
    lv_obj_set_size(ui->screen_timeauto_img, 48, 48);

    //Write style for screen_timeauto_img, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->screen_timeauto_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->screen_timeauto_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_timeauto_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_timeauto_img, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_timeauto_sw
    ui->screen_timeauto_sw = lv_switch_create(ui->screen_setting_cont);
    lv_obj_set_pos(ui->screen_timeauto_sw, 210, 120);
    lv_obj_set_size(ui->screen_timeauto_sw, 60, 27);

    //Write style for screen_timeauto_sw, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_timeauto_sw, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_timeauto_sw, lv_color_hex(0xe6e2e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_timeauto_sw, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_timeauto_sw, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_timeauto_sw, 20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_timeauto_sw, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_timeauto_sw, Part: LV_PART_INDICATOR, State: LV_STATE_CHECKED.
    lv_obj_set_style_bg_opa(ui->screen_timeauto_sw, 255, LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(ui->screen_timeauto_sw, lv_color_hex(0x2195f6), LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_bg_grad_dir(ui->screen_timeauto_sw, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_border_width(ui->screen_timeauto_sw, 0, LV_PART_INDICATOR|LV_STATE_CHECKED);

    //Write style for screen_timeauto_sw, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_timeauto_sw, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_timeauto_sw, lv_color_hex(0xffffff), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_timeauto_sw, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_timeauto_sw, 0, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_timeauto_sw, 10, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes screen_view_label
    ui->screen_view_label = lv_label_create(ui->screen_setting_cont);
    lv_label_set_text(ui->screen_view_label, "关于");
    lv_label_set_long_mode(ui->screen_view_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_view_label, 15, 171);
    lv_obj_set_size(ui->screen_view_label, 280, 155);

    //Write style for screen_view_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_view_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_view_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_view_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_view_label, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_view_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_view_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_view_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_view_label, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_view_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_view_label, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_view_label, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_view_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_view_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_view_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_view_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_view_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_viewlabel
    ui->screen_viewlabel = lv_label_create(ui->screen_setting_cont);
    lv_label_set_text(ui->screen_viewlabel, "           LVGL+FreeRTOS\n型号                   STM32F429IGT6\nLVGL版本                         V8.3.11\nFreeRTOS版本                 V10.5.1\n运行内存                             256KB\nSDRAM                               32MB\nSD卡存储                             32GB");
    lv_label_set_long_mode(ui->screen_viewlabel, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_viewlabel, 15, 198);
    lv_obj_set_size(ui->screen_viewlabel, 275, 130);

    //Write style for screen_viewlabel, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_viewlabel, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_viewlabel, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_viewlabel, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_viewlabel, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_viewlabel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_setreturn_label
    ui->screen_setreturn_label = lv_label_create(ui->screen_setting_cont);
    lv_label_set_text(ui->screen_setreturn_label, "" LV_SYMBOL_CLOSE " ");
    lv_label_set_long_mode(ui->screen_setreturn_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_setreturn_label, 257, 0);
    lv_obj_set_size(ui->screen_setreturn_label, 48, 23);
    lv_obj_add_flag(ui->screen_setreturn_label, LV_OBJ_FLAG_CLICKABLE);

    //Write style for screen_setreturn_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_setreturn_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_setreturn_label, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_setreturn_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_setreturn_label, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_setreturn_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_setreturn_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_setreturn_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_setreturn_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_setreturn_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_setreturn_label, 7, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_setreturn_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_setreturn_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_setreturn_label, 13, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_setreturn_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_warning_cont
    ui->screen_warning_cont = lv_obj_create(ui->screen);
    lv_obj_set_pos(ui->screen_warning_cont, 218, 70);
    lv_obj_set_size(ui->screen_warning_cont, 400, 230);
    lv_obj_set_scrollbar_mode(ui->screen_warning_cont, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(ui->screen_warning_cont, LV_OBJ_FLAG_HIDDEN);

    //Write style for screen_warning_cont, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_warning_cont, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_warning_cont, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_warning_cont, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_warning_cont, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_warning_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_warning_cont, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_warning_cont, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_warning_cont, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_warning_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_warning_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_warning_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_warning_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_warning_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_warning_win
    ui->screen_warning_win = lv_win_create(ui->screen_warning_cont, 40);
    lv_obj_t * screen_warning_win_title = lv_win_add_title(ui->screen_warning_win, "warning");
    ui->screen_warning_win_item0 = lv_win_add_btn(ui->screen_warning_win, LV_SYMBOL_CLOSE, 40);
    lv_obj_t *screen_warning_win_label = lv_label_create(lv_win_get_content(ui->screen_warning_win));
    lv_label_set_text(screen_warning_win_label, "");
    lv_obj_set_scrollbar_mode(lv_win_get_content(ui->screen_warning_win), LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_pos(ui->screen_warning_win, 0, 0);
    lv_obj_set_size(ui->screen_warning_win, 400, 230);
    lv_obj_set_scrollbar_mode(ui->screen_warning_win, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_warning_win, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_warning_win, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_warning_win, lv_color_hex(0xeeeef6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_warning_win, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(ui->screen_warning_win, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_warning_win, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_warning_win_extra_content_main_default
    static lv_style_t style_screen_warning_win_extra_content_main_default;
    ui_init_style(&style_screen_warning_win_extra_content_main_default);

    lv_style_set_bg_opa(&style_screen_warning_win_extra_content_main_default, 255);
    lv_style_set_bg_color(&style_screen_warning_win_extra_content_main_default, lv_color_hex(0xeeeef6));
    lv_style_set_bg_grad_dir(&style_screen_warning_win_extra_content_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_text_color(&style_screen_warning_win_extra_content_main_default, lv_color_hex(0x393c41));
    lv_style_set_text_font(&style_screen_warning_win_extra_content_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_warning_win_extra_content_main_default, 255);
    lv_style_set_text_letter_space(&style_screen_warning_win_extra_content_main_default, 0);
    lv_style_set_text_line_space(&style_screen_warning_win_extra_content_main_default, 2);
    lv_obj_add_style(lv_win_get_content(ui->screen_warning_win), &style_screen_warning_win_extra_content_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_warning_win_extra_header_main_default
    static lv_style_t style_screen_warning_win_extra_header_main_default;
    ui_init_style(&style_screen_warning_win_extra_header_main_default);

    lv_style_set_bg_opa(&style_screen_warning_win_extra_header_main_default, 255);
    lv_style_set_bg_color(&style_screen_warning_win_extra_header_main_default, lv_color_hex(0xe6e6e6));
    lv_style_set_bg_grad_dir(&style_screen_warning_win_extra_header_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_text_color(&style_screen_warning_win_extra_header_main_default, lv_color_hex(0x393c41));
    lv_style_set_text_font(&style_screen_warning_win_extra_header_main_default, &lv_font_montserratMedium_18);
    lv_style_set_text_opa(&style_screen_warning_win_extra_header_main_default, 255);
    lv_style_set_text_letter_space(&style_screen_warning_win_extra_header_main_default, 0);
    lv_style_set_text_line_space(&style_screen_warning_win_extra_header_main_default, 2);
    lv_style_set_pad_top(&style_screen_warning_win_extra_header_main_default, 5);
    lv_style_set_pad_right(&style_screen_warning_win_extra_header_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_warning_win_extra_header_main_default, 5);
    lv_style_set_pad_left(&style_screen_warning_win_extra_header_main_default, 5);
    lv_style_set_pad_column(&style_screen_warning_win_extra_header_main_default, 5);
    lv_obj_add_style(lv_win_get_header(ui->screen_warning_win), &style_screen_warning_win_extra_header_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_warning_win_extra_btns_main_default
    static lv_style_t style_screen_warning_win_extra_btns_main_default;
    ui_init_style(&style_screen_warning_win_extra_btns_main_default);

    lv_style_set_radius(&style_screen_warning_win_extra_btns_main_default, 8);
    lv_style_set_border_width(&style_screen_warning_win_extra_btns_main_default, 0);
    lv_style_set_bg_opa(&style_screen_warning_win_extra_btns_main_default, 255);
    lv_style_set_bg_color(&style_screen_warning_win_extra_btns_main_default, lv_color_hex(0x2195f6));
    lv_style_set_bg_grad_dir(&style_screen_warning_win_extra_btns_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_shadow_width(&style_screen_warning_win_extra_btns_main_default, 0);
    lv_obj_add_style(ui->screen_warning_win_item0, &style_screen_warning_win_extra_btns_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_warning_label
    ui->screen_warning_label = lv_label_create(ui->screen_warning_cont);
    lv_label_set_text(ui->screen_warning_label, "Alarm goingoff");
    lv_label_set_long_mode(ui->screen_warning_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_warning_label, 80, 99);
    lv_obj_set_size(ui->screen_warning_label, 219, 51);

    //Write style for screen_warning_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_warning_label, lv_color_hex(0xf00000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_warning_label, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_warning_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_warning_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_warning_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
	
	    //Write codes screen_music_cont
    ui->screen_music_cont = lv_obj_create(ui->screen);
    lv_obj_set_pos(ui->screen_music_cont, 252, 240);
    lv_obj_set_size(ui->screen_music_cont, 320, 240);
    lv_obj_set_scrollbar_mode(ui->screen_music_cont, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(ui->screen_music_cont, LV_OBJ_FLAG_HIDDEN);

    //Write style for screen_music_cont, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_cont, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_music_cont, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_music_cont, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_music_cont, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_cont, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_cont, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music_cont, lv_color_hex(0x414141), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music_cont, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_cont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_control
    ui->screen_music_control = lv_obj_create(ui->screen_music_cont);
    lv_obj_set_pos(ui->screen_music_control, 0, 190);
    lv_obj_set_size(ui->screen_music_control, 320, 50);
    lv_obj_set_scrollbar_mode(ui->screen_music_control, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_music_control, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_control, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_music_control, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_music_control, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_music_control, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_control, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_control, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music_control, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music_control, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_control, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_control, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_control, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_control, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_control, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_last_btn
    ui->screen_music_last_btn = lv_btn_create(ui->screen_music_cont);
    ui->screen_music_last_btn_label = lv_label_create(ui->screen_music_last_btn);
    lv_label_set_text(ui->screen_music_last_btn_label, "" LV_SYMBOL_PREV " ");
    lv_label_set_long_mode(ui->screen_music_last_btn_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_last_btn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_last_btn, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_music_last_btn_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_music_last_btn, 80, 195);
    lv_obj_set_size(ui->screen_music_last_btn, 40, 40);

    //Write style for screen_music_last_btn, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music_last_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_music_last_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_last_btn, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_last_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_last_btn, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_last_btn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_last_btn, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_last_btn, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_play_btn
    ui->screen_music_play_btn = lv_btn_create(ui->screen_music_cont);
    ui->screen_music_play_btn_label = lv_label_create(ui->screen_music_play_btn);
    lv_label_set_text(ui->screen_music_play_btn_label, "" LV_SYMBOL_PAUSE "  ");
    lv_label_set_long_mode(ui->screen_music_play_btn_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_play_btn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_play_btn, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_music_play_btn_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_music_play_btn, 140, 195);
    lv_obj_set_size(ui->screen_music_play_btn, 40, 40);
    lv_obj_add_flag(ui->screen_music_play_btn, LV_OBJ_FLAG_CLICKABLE);

    //Write style for screen_music_play_btn, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music_play_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_music_play_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_play_btn, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_play_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_play_btn, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_play_btn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_play_btn, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_play_btn, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_play_btn, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_bg_opa(ui->screen_music_play_btn, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_border_width(ui->screen_music_play_btn, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_radius(ui->screen_music_play_btn, 5, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_music_play_btn, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_music_play_btn, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_music_play_btn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_music_play_btn, 255, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write codes screen_music_next_btn
    ui->screen_music_next_btn = lv_btn_create(ui->screen_music_cont);
    ui->screen_music_next_btn_label = lv_label_create(ui->screen_music_next_btn);
    lv_label_set_text(ui->screen_music_next_btn_label, "" LV_SYMBOL_NEXT " ");
    lv_label_set_long_mode(ui->screen_music_next_btn_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_next_btn_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_next_btn, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_music_next_btn_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_music_next_btn, 200, 193);
    lv_obj_set_size(ui->screen_music_next_btn, 40, 40);

    //Write style for screen_music_next_btn, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music_next_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_music_next_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_next_btn, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_next_btn, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_next_btn, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_next_btn, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_next_btn, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_next_btn, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_return
    ui->screen_music_return = lv_btn_create(ui->screen_music_cont);
    ui->screen_music_return_label = lv_label_create(ui->screen_music_return);
    lv_label_set_text(ui->screen_music_return_label, "" LV_SYMBOL_CLOSE " ");
    lv_label_set_long_mode(ui->screen_music_return_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_return_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_return, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_music_return_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_music_return, 290, 3);
    lv_obj_set_size(ui->screen_music_return, 25, 25);

    //Write style for screen_music_return, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_music_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_return, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_return, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_return, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_return, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_return, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_return, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_roller
    ui->screen_music_roller = lv_roller_create(ui->screen_music_cont);
    lv_roller_set_options(ui->screen_music_roller, "反方向的钟-周杰伦.mp3\n平凡之路.Live.-朴树.mp3\n十年-陈奕迅.mp3\n英雄-doa.mp3", LV_ROLLER_MODE_INFINITE);
    lv_obj_set_pos(ui->screen_music_roller, 36, 32);
    lv_obj_set_width(ui->screen_music_roller, 250);

    //Write style for screen_music_roller, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_radius(ui->screen_music_roller, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music_roller, lv_color_hex(0x414141), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music_roller, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_roller, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_roller, &lv_font_SourceHanSerifSC_Regular_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_roller, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_music_roller, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_music_roller, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_music_roller, lv_color_hex(0xe6e6e6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_music_roller, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_roller, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_roller, Part: LV_PART_SELECTED, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music_roller, 255, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music_roller, lv_color_hex(0x2195f6), LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music_roller, LV_GRAD_DIR_NONE, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_roller, lv_color_hex(0xFFFFFF), LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_roller, &lv_font_SourceHanSerifSC_Regular_12, LV_PART_SELECTED|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_roller, 255, LV_PART_SELECTED|LV_STATE_DEFAULT);

    lv_roller_set_visible_row_count(ui->screen_music_roller, 5);

    //The custom code of screen.
    date_time = lv_timer_create(date_time_cb,100,NULL);

    //Update current screen layout.
    lv_obj_update_layout(ui->screen);

    //Init events for screen.
    events_init_screen(ui);
}
