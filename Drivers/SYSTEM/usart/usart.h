                                                                                  #ifndef _USART_H
#define _USART_H

#include "stm32f4xx.h"
#include <stdio.h>
#include <string.h>

//DEBUG串口波特率
#define DEBUG_USART_BAUDRATE                    115200

//引脚定义 DEBUG_USART
/*******************************************************/
#define DEBUG_USART                             USART1
#define DEBUG_USART_CLK_ENABLE()                __USART1_CLK_ENABLE();



#define DEBUG_USART_RX_GPIO_PORT                GPIOA
#define DEBUG_USART_RX_GPIO_CLK_ENABLE()        __GPIOA_CLK_ENABLE()
#define DEBUG_USART_RX_PIN                      GPIO_PIN_10
#define DEBUG_USART_RX_AF                       GPIO_AF7_USART1

#define DEBUG_USART_TX_GPIO_PORT                GPIOA
#define DEBUG_USART_TX_GPIO_CLK_ENABLE()        __GPIOA_CLK_ENABLE()
#define DEBUG_USART_TX_PIN                      GPIO_PIN_9
#define DEBUG_USART_TX_AF                       GPIO_AF7_USART1

#define DEBUG_USART_IRQHandler                  USART1_IRQHandler
#define DEBUG_USART_IRQ                 		USART1_IRQn
/************************************************************/

//ESP8266串口波特率
#define ESP8266_USART_BAUDRATE                  115200
//引脚定义 ESP8266_USART
/*******************************************************/
#define ESP8266_USART                           USART3
#define ESP8266_USART_CLK_ENABLE()              __USART3_CLK_ENABLE();


#define ESP8266_USART_RX_GPIO_PORT              GPIOB                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               
#define ESP8266_USART_RX_GPIO_CLK_ENABLE()      __GPIOC_CLK_ENABLE()
#define ESP8266_USART_RX_PIN                    GPIO_PIN_11
#define ESP8266_USART_RX_AF                     GPIO_AF7_USART3

#define ESP8266_USART_TX_GPIO_PORT              GPIOB
#define ESP8266_USART_TX_GPIO_CLK_ENABLE()      __GPIOC_CLK_ENABLE()
#define ESP8266_USART_TX_PIN                    GPIO_PIN_10
#define ESP8266_USART_TX_AF                     GPIO_AF7_USART3

#define ESP8266_USART_IRQHandler                USART3_IRQHandler
#define ESP8266_USART_IRQ                 		USART3_IRQn
/************************************************************/

#define DEBUG_REC_LEN 1024
#define ESP8266_REC_LEN 1024
#define RXBUFFLEN 1

void Usart_SendString(uint8_t *str);
void DEBUG_USART_Config(void);

void ESP8266_Cmd(uint8_t *str);
void ESP8266_USART_Config(void);

extern UART_HandleTypeDef Debug_UartHandle;

extern uint16_t debug_rx_sta;
extern uint8_t debug_rx_buff[DEBUG_REC_LEN];
extern uint8_t rx_buff[RXBUFFLEN];


extern UART_HandleTypeDef ESP8266_UartHandle;
extern uint8_t esp8266_usart_rx_buff[1024];
extern uint8_t esp8266_rx_buff[RXBUFFLEN];

#endif




