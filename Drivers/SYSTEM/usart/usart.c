#include "./SYSTEM/usart/usart.h"


///重定向c库函数printf到串口DEBUG_USART，重定向后可使用printf函数
int fputc(int ch, FILE *f)
{
	/* 发送一个字节数据到串口DEBUG_USART */
	HAL_UART_Transmit(&Debug_UartHandle, (uint8_t *)&ch, 1, 1000);	

	return (ch);
}

///重定向c库函数scanf到串口DEBUG_USART，重写向后可使用scanf、getchar等函数
int fgetc(FILE *f)
{	
	int ch;
	HAL_UART_Receive(&Debug_UartHandle, (uint8_t *)&ch, 1, 1000);	
	return (ch);
}

/********************DEBUG_USART   define********************/
UART_HandleTypeDef Debug_UartHandle;
uint8_t debug_rx_buff[DEBUG_REC_LEN];   //debug接收信息缓冲

/*  接收状态
 *  bit15，      接收完成标志
 *  bit14，      接收到0x0d
 *  bit13~0，    接收到的有效字节数目
*/
uint16_t debug_rx_sta=0;
uint8_t rx_buff[RXBUFFLEN];
/***********************************************************/

/*******************ESP8266_USART  define*******************/
UART_HandleTypeDef ESP8266_UartHandle;
uint8_t esp8266_usart_rx_buff[ESP8266_REC_LEN];
uint8_t esp8266_rx_buff[RXBUFFLEN];
/***********************************************************/

/**
  * @brief  调试串口1中断服务函数
  * @param  None
  * @retval None
  */

void DEBUG_USART_IRQHandler(void)
{
	HAL_UART_IRQHandler(&Debug_UartHandle);
}

/**
  * @brief  ESP8266串口中断服务函数
  * @param  None
  * @retval None
  */

void ESP8266_USART_IRQHandler(void)
{
	HAL_UART_IRQHandler(&ESP8266_UartHandle);
}

 /**
  * @brief  DEBUG_USART GPIO 配置,工作模式配置。115200 8-N-1
  * @param  无
  * @retval 无
  */  
void DEBUG_USART_Config(void)
{ 
	Debug_UartHandle.Instance          = DEBUG_USART;
	
	Debug_UartHandle.Init.BaudRate     = DEBUG_USART_BAUDRATE;
	Debug_UartHandle.Init.WordLength   = UART_WORDLENGTH_8B;
	Debug_UartHandle.Init.StopBits     = UART_STOPBITS_1;
	Debug_UartHandle.Init.Parity       = UART_PARITY_NONE;
	Debug_UartHandle.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
	Debug_UartHandle.Init.Mode         = UART_MODE_TX_RX;

	HAL_UART_Init(&Debug_UartHandle);
	/* 该函数会开启接收中断：标志位UART_IT_RXNE，并且设置接收缓冲以及接收缓冲接收最大数据量 */
    HAL_UART_Receive_IT(&Debug_UartHandle, (uint8_t *)rx_buff, RXBUFFLEN);	
}

 /**
  * @brief  ESP8266_USART GPIO 配置,工作模式配置。115200 8-N-1
  * @param  无
  * @retval 无
  */  
void ESP8266_USART_Config(void)
{ 
	ESP8266_UartHandle.Instance          = ESP8266_USART;
	
	ESP8266_UartHandle.Init.BaudRate     = ESP8266_USART_BAUDRATE;
	ESP8266_UartHandle.Init.WordLength   = UART_WORDLENGTH_8B;
	ESP8266_UartHandle.Init.StopBits     = UART_STOPBITS_1;
	ESP8266_UartHandle.Init.Parity       = UART_PARITY_NONE;
	ESP8266_UartHandle.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
	ESP8266_UartHandle.Init.Mode         = UART_MODE_TX_RX;

	HAL_UART_Init(&ESP8266_UartHandle);
	/* 该函数会开启接收中断：标志位UART_IT_RXNE，并且设置接收缓冲以及接收缓冲接收最大数据量 */
    HAL_UART_Receive_IT(&ESP8266_UartHandle, (uint8_t *)esp8266_rx_buff, RXBUFFLEN);	
}


/**
  * @brief UART MSP 初始化 
  * @param huart: UART handle
  * @retval 无
  */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{  
	GPIO_InitTypeDef  GPIO_InitStruct;

	if(huart->Instance==DEBUG_USART)
	{
		DEBUG_USART_CLK_ENABLE();

		DEBUG_USART_RX_GPIO_CLK_ENABLE();
		DEBUG_USART_TX_GPIO_CLK_ENABLE();
	  
		/**USART1 GPIO Configuration    
		  PA9     ------> USART1_TX
		  PA10    ------> USART1_RX 
		  */
		/* 配置Tx引脚为复用功能  */
		GPIO_InitStruct.Pin = DEBUG_USART_TX_PIN;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.Alternate = DEBUG_USART_TX_AF;
		HAL_GPIO_Init(DEBUG_USART_TX_GPIO_PORT, &GPIO_InitStruct);

		/* 配置Rx引脚为复用功能 */
		GPIO_InitStruct.Pin = DEBUG_USART_RX_PIN;
		GPIO_InitStruct.Alternate = DEBUG_USART_RX_AF;
		HAL_GPIO_Init(DEBUG_USART_RX_GPIO_PORT, &GPIO_InitStruct); 

		HAL_NVIC_SetPriority(DEBUG_USART_IRQ ,1,1);	//抢占优先级1，子优先级1
		HAL_NVIC_EnableIRQ(DEBUG_USART_IRQ );		    //使能USART1中断通道 
	}
	else if(huart->Instance==ESP8266_USART)
	{
		ESP8266_USART_CLK_ENABLE();
		
		ESP8266_USART_RX_GPIO_CLK_ENABLE();
		ESP8266_USART_TX_GPIO_CLK_ENABLE();
		
		/**USART3 GPIO Configuration    
		  PC10     ------> USART3_TX
		  PC11     ------> USART3_RX 
		  */
		/* 配置Tx引脚为复用功能  */
		GPIO_InitStruct.Pin = ESP8266_USART_TX_PIN;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
		GPIO_InitStruct.Pull = GPIO_PULLUP;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		GPIO_InitStruct.Alternate = ESP8266_USART_TX_AF;
		HAL_GPIO_Init(ESP8266_USART_TX_GPIO_PORT, &GPIO_InitStruct);

		/* 配置Rx引脚为复用功能 */
		GPIO_InitStruct.Pin = ESP8266_USART_RX_PIN;
		GPIO_InitStruct.Alternate = ESP8266_USART_RX_AF;
		HAL_GPIO_Init(ESP8266_USART_RX_GPIO_PORT, &GPIO_InitStruct); 

		HAL_NVIC_SetPriority(ESP8266_USART_IRQ ,1,1);	//抢占优先级1，子优先级1
		HAL_NVIC_EnableIRQ(ESP8266_USART_IRQ );		    //使能USART3中断通道 
	}
 
}


/*****************  发送字符串 **********************/
void Usart_SendString(uint8_t *str)
{
	unsigned int k=0;
	do 
	{
	  HAL_UART_Transmit(&Debug_UartHandle,(uint8_t *)(str + k) ,1,1000);
	  k++;
	} while(*(str + k)!='\0');
}

void ESP8266_SendString(uint8_t *str)
{
	unsigned int k=0;
	do 
	{
	  HAL_UART_Transmit(&ESP8266_UartHandle,(uint8_t *)(str + k) ,1,1000);
	  k++;
	} while(*(str + k)!='\0');
}

void ESP8266_Cmd(uint8_t *str)
{
	memset(esp8266_usart_rx_buff,0,ESP8266_REC_LEN);
	ESP8266_SendString((uint8_t *)str);
 
}


 /**
 * @brief       Rx传输回调函数
 * @param       huart: UART句柄类型指针
 * @retval      无
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == DEBUG_USART)            /* 如果是串口1 */
    {
        if ((debug_rx_sta & 0x8000) == 0)     /* 接收未完成 */
        {
            if (debug_rx_sta & 0x4000)        /* 接收到了0x0d */
            {
                if (rx_buff[0] != 0x0a) 
                {
                    debug_rx_sta = 0;         /* 接收错误,重新开始 */
                }
                else 
                {
                    debug_rx_sta |= 0x8000;   /* 接收完成了 */
                }
            }
            else                                /* 还没收到0X0D */
            {
                if (rx_buff[0] == 0x0d)
                {
                    debug_rx_sta |= 0x4000;
                }
                else
                {
                    debug_rx_buff[debug_rx_sta & 0X3FFF] = rx_buff[0] ;
                    debug_rx_sta++;
                    if (debug_rx_sta > (DEBUG_REC_LEN - 1))
                    {
                        debug_rx_sta = 0;     /* 接收数据错误,重新开始接收 */
                    }
                }
            }
        }
        HAL_UART_Receive_IT(&Debug_UartHandle, (uint8_t *)rx_buff, RXBUFFLEN);
    }
	else if(huart->Instance==ESP8266_USART)
	{
		static uint16_t idx = 0;
        esp8266_usart_rx_buff[idx++] = esp8266_rx_buff[0]; // 存每字节到缓冲

        // 新帧以\n结束（AT命令一帧一般如此），或超出缓冲自动结束
        if (esp8266_rx_buff[0] == '\n' || idx >= ESP8266_REC_LEN)
        {
            esp8266_usart_rx_buff[idx] = '\0'; // C字符串结束
            idx = 0;                          // 下次新帧归零
        }

        // 启动下一字节接收
        HAL_UART_Receive_IT(&ESP8266_UartHandle, (uint8_t *)esp8266_rx_buff, RXBUFFLEN);
	}
}

/*********************************************END OF FILE**********************/

