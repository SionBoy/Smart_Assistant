#include "./flame/flame.h"
#include "./mq-135/bsp_adc.h"
#include "./SYSTEM/delay/delay.h"
#include "math.h"

void FLAME_DO_Init(void)
{
    GPIO_InitTypeDef gpio_init = {0};
    
    FLAME_DO_CLK_ENABLE();
    gpio_init.Pin = FLAME_DO_PIN;
    gpio_init.Mode = GPIO_MODE_INPUT;
    gpio_init.Pull = GPIO_NOPULL;       // 内部上拉，保证无火焰时读取高电平
    gpio_init.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(FLAME_DO_PORT, &gpio_init);
}

// 轮询读取火焰状态
uint8_t FLAME_IsDetected(void)
{
    GPIO_PinState state = HAL_GPIO_ReadPin(FLAME_DO_PORT, FLAME_DO_PIN);
    return (state == FLAME_ACTIVE_LEVEL) ? 1 : 0;
}

