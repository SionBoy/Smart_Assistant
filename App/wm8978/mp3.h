#ifndef __MP3_H__
#define __MP3_H__

#include <inttypes.h>
#include "stm32f4xx.h"
#include "./wm8978/wm8978.h"
#include "main.h"


/* 状态 */
enum
{
	STA_IDLE = 0,	/* 待机状态 */
	STA_PLAYING,	/* 放音状态 */
	STA_PAUSED,		/* 暂停 */
	STA_ERR,			/*  error  */
};

typedef struct
{
	uint8_t ucVolume;			/* 当前放音音量 */
	uint8_t ucStatus;			/* 状态，0表示待机，1表示播放中，2 出错 */	
	uint32_t ucFreq;			/* 采样频率 */
}MP3_TYPE;	

int mp3_play_song(const char *mp3file);

void MP3Player_I2S_DMA_TX_Callback(void);
void music_task(void const * argument);

void mp3Player_Pause(void);
void mp3Player_Resume(void);
void mp3Player_Next(void);
void mp3Player_Prev(void);
void mp3Player_JumpTo(int index);

#endif  /* __MP3_H__   */
