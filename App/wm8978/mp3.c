#include "./wm8978/mp3.h"
#include <stdio.h>
#include <string.h>
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "ff.h" 
#include "./wm8978/mp3Player.h"
#include "mp3dec.h"
#include "./led/bsp_led.h" 


/* --- 新增的全局/静态控制变量 --- */
static const char **mp3_playlist = NULL;
static int mp3_playlist_count = 0;
static int mp3_current_index = 0;


/* 请求标志（由外部控制函数设置，播放器在合适时机响应） */
volatile uint8_t mp3_next_req = 0;
volatile uint8_t mp3_prev_req = 0;
volatile int mp3_request_index = -1;



/* 结束原因（mp3PlayerDemo 返回值）:
   0 = 文件正常结束
   1 = 用户请求下一首
   2 = 用户请求上一首
   3 = 被外部中止/错误
*/
volatile int mp3_finish_reason= 0;

/* 推荐使用以下格式mp3文件：
 * 采样率：44100Hz
 * 声  道：2
 * 比特率：320kbps
 */

/* 处理立体声音频数据时，输出缓冲区需要的最大大小为2304*16/8字节(16为PCM数据为16位)，
 * 这里我们定义MP3BUFFER_SIZE为2304，实际输出缓冲区为MP3BUFFER_SIZE*2个字节
 */
#define MP3BUFFER_SIZE  2304		
#define INPUTBUF_SIZE   3000	

static HMP3Decoder		Mp3Decoder;			/* mp3解码器指针	*/
static MP3FrameInfo		Mp3FrameInfo;		/* mP3帧信息  */
static MP3_TYPE mp3player;         /* mp3播放设备 */
uint8_t Isread=0;           /* DMA传输完成标志 */
static uint8_t bufflag=0;          /* 数据缓存区选择标志 */


uint8_t inputbuf[INPUTBUF_SIZE]={0};        /* 解码输入缓冲区，1940字节为最大MP3帧大小  */
static short outbuffer[2][MP3BUFFER_SIZE];  /* 解码输出缓冲区，也是I2S输入数据，实际占用字节数：RECBUFFER_SIZE*2 */

FIL file;											/* file objects */
FILINFO finfo;
FRESULT result; 
UINT bw;            					/* File R/W count */

/* 仅允许本文件内调用的函数声明 */
void MP3Player_I2S_DMA_TX_Callback(void);


void mp3Player_SetPlaylist(const char **list, int count)
{
	mp3_playlist = list;
	mp3_playlist_count = count;
	mp3_current_index = 0;
}

void mp3Player_Pause(void)
{
	if (mp3player.ucStatus == STA_PLAYING)
	{
		mp3player.ucStatus = STA_PAUSED;
        /* 仅数字静音，不停止 DMA，避免恢复困难 */
        wm8978_SetOUT2Volume(0);
	}
}

void mp3Player_Resume(void)
{
	 if (mp3player.ucStatus == STA_PAUSED)
    {
        /* 取消静音 */
        wm8978_SetOUT2Volume(mp3player.ucVolume);

        mp3player.ucStatus = STA_PLAYING;

    }
}

void mp3Player_Next(void)
{
	mp3_next_req = 1;
	Isread = 1;
}

void mp3Player_Prev(void)
{
	mp3_prev_req = 1;
	Isread = 1;
}

void mp3Player_JumpTo(int index)
{
    if (mp3_playlist == NULL) return;
    if (index < 0 || index >= mp3_playlist_count) return;
    mp3_request_index = index;
    /* 让播放循环尽快处理请求 */
    mp3_next_req = 1;
    Isread = 1;
}


extern lv_ui guider_ui;
extern SemaphoreHandle_t xLVGL;
/**
  * @brief   MP3格式音频播放主程序（单文件）
  * @param   mp3file 文件路径
  * @retval  int 结束原因（参见顶部注释）
  */
int mp3_play_song(const char *mp3file)
{
	uint8_t *read_ptr=inputbuf;
	uint32_t frames=0;
	int err=0, i=0, outputSamps=0;
	int	read_offset = 0;				/* 读偏移指针 */
	int	bytes_left = 0;					/* 剩余字节数 */

	mp3player.ucFreq=I2S_AUDIOFREQ_DEFAULT;
	mp3player.ucStatus=STA_IDLE;
	mp3player.ucVolume=45;

	result=f_open(&file,mp3file,FA_READ);
	if(result!=FR_OK)
	{
		printf("Open mp3file :%s fail!!!->%d\r\n",mp3file,result);
		result = f_close (&file);
		return 3;	/* 错误退出 */
	}
	printf("当前播放文件 -> %s\n",mp3file);
	
	if (xLVGL != NULL) {
		if (xSemaphoreTake(xLVGL, pdMS_TO_TICKS(200))) {
			lv_roller_set_selected(guider_ui.screen_music_roller, mp3_current_index, LV_ANIM_OFF);
			xSemaphoreGive(xLVGL);
		}
	}

	//初始化MP3解码器
	Mp3Decoder = MP3InitDecoder();
	if(Mp3Decoder==0)
	{
		printf("初始化helix解码库设备失败\n");
		f_close(&file);
		return 3;	/* 停止播放 */
	}
	printf("初始化中...\n");

	delay_ms(10);	/* 延迟一段时间，等待I2S中断结束 */
	wm8978_Reset();		/* 复位WM8978到复位状态 */
	/* 配置WM8978芯片，输入为DAC，输出为扬声器 */
	wm8978_CfgAudioPath(DAC_ON, SPK_ON);

	/* 调节音量，左右相同音量 */
	wm8978_SetOUT1Volume(mp3player.ucVolume);
	wm8978_SetOUT2Volume(mp3player.ucVolume);

	/* 配置WM8978音频接口为飞利浦标准I2S接口，16bit */
	wm8978_CfgAudioIF(I2S_STANDARD_PHILIPS, 16);

	/*  初始化并配置I2S  */
	I2S_Stop();
	I2S_GPIO_Config();
	I2Sx_Mode_Config(I2S_STANDARD_PHILIPS,I2S_DATAFORMAT_16B,mp3player.ucFreq);
	I2S_DMA_TX_Callback=MP3Player_I2S_DMA_TX_Callback;
	I2Sx_TX_DMA_Init((uint32_t)&outbuffer[0],(uint32_t)&outbuffer[1],MP3BUFFER_SIZE);

	bufflag=0;
	Isread=0;

	mp3player.ucStatus = STA_PLAYING;		/* 待机状态 */
	result=f_read(&file,inputbuf,INPUTBUF_SIZE,&bw);
	if(result!=FR_OK)
	{
		printf("读取%s失败 -> %d\r\n",mp3file,result);
		MP3FreeDecoder(Mp3Decoder);
		f_close(&file);
		return 3;
	}
	read_ptr=inputbuf;
	bytes_left=bw;
	mp3_finish_reason = 0;

	/* 进入主程序循环体 */
	while(mp3player.ucStatus == STA_PLAYING || mp3player.ucStatus == STA_PAUSED)
	{

		/* 如果暂停，停止I2S播放并等待恢复 */
		if (mp3player.ucStatus == STA_PAUSED)
		{
	
			/* 当处于暂停时，仍可响应上一/下一首请求（由外部设置 mp3_next_req/mp3_prev_req） */
			if (mp3_next_req) { mp3_finish_reason = 1; break; }
			if (mp3_prev_req) { mp3_finish_reason = 2; break; }
			vTaskDelay(pdMS_TO_TICKS(50));
			continue;
		}

		read_offset = MP3FindSyncWord(read_ptr, bytes_left);	//寻找帧同步，返回第一个同步字的位置
		if(read_offset < 0)																		//没有找到同步字
		{
			result=f_read(&file,inputbuf,INPUTBUF_SIZE,&bw);
			if(result!=FR_OK)
			{
				printf("读取%s失败 -> %d\r\n",mp3file,result);
				break;
			}
			read_ptr=inputbuf;
			bytes_left=bw;
			continue;																							//跳出循环2，回到循环1
		}
		read_ptr += read_offset;					//偏移至同步字的位置
		bytes_left -= read_offset;				//同步字之后的数据大小
		if(bytes_left < 1024)							//补充数据
		{
			/* 注意这个地方因为采用的是DMA读取，所以一定要4字节对齐  */
			i=(uint32_t)(bytes_left)&3;									//判断多余的字节
			if(i) i=4-i;														//需要补充的字节
			memcpy(inputbuf+i, read_ptr, bytes_left);	//从对齐位置开始复制
			read_ptr = inputbuf+i;										//指向数据对齐位置
			result = f_read(&file, inputbuf+bytes_left+i, INPUTBUF_SIZE-bytes_left-i, &bw);//补充数据
			if(result!=FR_OK)
			{
				printf("读取%s失败 -> %d\r\n",mp3file,result);
				break;
			}
			bytes_left += bw;										//有效数据流大小
		}
		err = MP3Decode(Mp3Decoder, &read_ptr, &bytes_left, outbuffer[bufflag], 0);					//bufflag开始解码 参数：mp3解码结构体、输入流指针、输入流大小、输出流指针、数据格式
		frames++;
		if (err != ERR_MP3_NONE)									//错误处理
		{
			switch (err)
			{
				case ERR_MP3_INDATA_UNDERFLOW:
					printf("ERR_MP3_INDATA_UNDERFLOW\r\n");
					result = f_read(&file, inputbuf, INPUTBUF_SIZE, &bw);
					read_ptr = inputbuf;
					bytes_left = bw;
					break;
				case ERR_MP3_MAINDATA_UNDERFLOW:
					/* do nothing - next call to decode will provide more mainData */
					printf("ERR_MP3_MAINDATA_UNDERFLOW\r\n");
					break;
				default:
					printf("UNKNOWN ERROR:%d\r\n", err);
					// 跳过此帧
					if (bytes_left > 0)
					{
						bytes_left --;
						read_ptr ++;
					}
					break;
			}
			Isread=1;
		}
		else		//解码无错误，准备把数据输出到PCM
		{
			MP3GetLastFrameInfo(Mp3Decoder, &Mp3FrameInfo);		//获取解码信息
			/* 输出到DAC */
			outputSamps = Mp3FrameInfo.outputSamps;							//PCM数据个数
			if (outputSamps > 0)
			{
				if (Mp3FrameInfo.nChans == 1)	//单声道
				{
					//单声道数据需要复制一份到另一个声道
					for (i = outputSamps - 1; i >= 0; i--)
					{
						outbuffer[bufflag][i * 2] = outbuffer[bufflag][i];
						outbuffer[bufflag][i * 2 + 1] = outbuffer[bufflag][i];
					}
					outputSamps *= 2;
				}//if (Mp3FrameInfo.nChans == 1)	//单声道
			}//if (outputSamps > 0)

			/* 根据解码信息设置采样率 */
			if (Mp3FrameInfo.samprate != mp3player.ucFreq)	//采样率
			{
				mp3player.ucFreq = Mp3FrameInfo.samprate;

				printf(" \r\n Bitrate       %dKbps", Mp3FrameInfo.bitrate/1000);
				printf(" \r\n Samprate      %dHz", mp3player.ucFreq);
				printf(" \r\n BitsPerSample %db", Mp3FrameInfo.bitsPerSample);
				printf(" \r\n nChans        %d", Mp3FrameInfo.nChans);
				printf(" \r\n Layer         %d", Mp3FrameInfo.layer);
				printf(" \r\n Version       %d", Mp3FrameInfo.version);
				printf(" \r\n OutputSamps   %d", Mp3FrameInfo.outputSamps);
				printf("\r\n");
				if(mp3player.ucFreq >= I2S_AUDIOFREQ_DEFAULT)	//I2S_AudioFreq_Default = 2，正常的帧，每次都要改速率
				{
					I2Sx_Mode_Config(I2S_STANDARD_PHILIPS,I2S_DATAFORMAT_16B,mp3player.ucFreq);						//根据采样率修改iis速率
					I2Sx_TX_DMA_Init((uint32_t)&outbuffer[0],(uint32_t)&outbuffer[1],outputSamps);//MP3BUFFER_SIZE);
				}
				I2S_Play_Start();
			}
		}//else 解码正常

		/* 检查外部请求（上一首/下一首） */
		if (mp3_next_req)
		{
			mp3_finish_reason = 1;
			break;
		}
		if (mp3_prev_req)
		{
			mp3_finish_reason = 2;
			break;
		}

		f_stat(mp3file, &finfo);
		if(file.fptr==finfo.fsize) 		//mp3文件读取完成，退出
		{
			printf("END\r\n");
			mp3_finish_reason = 0;
			break;
		}

		while(Isread==0)
		{
			vTaskDelay(pdMS_TO_TICKS(1));
		}
		Isread=0;
	}
	I2S_Stop();
	mp3player.ucStatus=STA_IDLE;
	MP3FreeDecoder(Mp3Decoder);
	f_close(&file);
	/* 清除请求标志（只清除与本文件播放相关的） */
	if (mp3_finish_reason == 1) mp3_next_req = 0;
	if (mp3_finish_reason == 2) mp3_prev_req = 0;

	printf("mp3_play_song end reason=%d\n", mp3_finish_reason);
	return mp3_finish_reason;
}

/* 在一个任务中循环播放播放列表（阻塞） */
void mp3Player_PlayPlaylist(void)
{
	if (mp3_playlist == NULL || mp3_playlist_count <= 0)
	{
		printf("播放列表为空\n");
		while(1) vTaskDelay(pdMS_TO_TICKS(500));
	}

	for (;;)
	{
		if (mp3_request_index != -1) {
			mp3_current_index = mp3_request_index;
			mp3_request_index = -1;
			continue; /* 直接进入播放新索引 */
		}
		if (mp3_current_index < 0) mp3_current_index = 0;
		if (mp3_current_index >= mp3_playlist_count) mp3_current_index = 0;

		const char *cur = mp3_playlist[mp3_current_index];
		int reason = mp3_play_song(cur);
		
		if (reason == 1) /* 下一首请求 */
		{
			mp3_current_index = (mp3_current_index + 1) % mp3_playlist_count;
		}
		else if (reason == 2) /* 上一首请求 */
		{
			mp3_current_index = (mp3_current_index - 1 + mp3_playlist_count) % mp3_playlist_count;
		}
		else if (reason == 0) /* 正常到文件结尾，自动下一首 */
		{
			mp3_current_index = (mp3_current_index + 1) % mp3_playlist_count;
		}
		else /* 错误或中止 */
		{
			printf("播放出错或被中止，reason=%d，等待后继续\n", reason);
			vTaskDelay(pdMS_TO_TICKS(500));
			/* 跳到下一首，避免一直卡在同一首 */
			mp3_current_index = (mp3_current_index + 1) % mp3_playlist_count;
		}
	}
}

void music_task(void const * argument)
{
	/* 播放列表*/
	static const char *mylist[] = {
		"0:/music/反方向的钟-周杰伦.mp3",
		"0:/music/平凡之路.Live.-朴树.mp3",
		"0:/music/十年-陈奕迅.mp3",
		"0:/music/英雄-doa.mp3"
		/* "0:/music/track2.mp3", */
		/* "0:/music/track3.mp3", */
	};
	mp3Player_SetPlaylist(mylist, sizeof(mylist)/sizeof(mylist[0]));

	if (wm8978_Init()==0)
	{
		printf("检测不到WM8978芯片!!!\n");
		while (1);	/* 停机 */
	}
	printf("初始化WM8978成功\r\n");

	/* 在这个任务里运行播放列表循环（会阻塞） */
	mp3Player_PlayPlaylist();

	/* 不应到这里 */
	for(;;) vTaskDelay(pdMS_TO_TICKS(1000));
}

void MP3Player_I2S_DMA_TX_Callback(void)
{
	if(I2Sx_TX_DMA_STREAM->CR&(1<<19)) //当前读取Memory1数据
	{
		bufflag=0;
	}
	else
	{
		bufflag=1;
	}
	
	Isread=1;
}


/***************************** (END OF FILE) *********************************/
