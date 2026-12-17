#include "./mq-135/bsp_adc.h"

__IO uint16_t ADC_ConvertedValue[RHEOSTAT_NOFCHANEL] = {0};
static DMA_HandleTypeDef DMA_Init_Handle;
static ADC_HandleTypeDef ADC_Handle;
static ADC_ChannelConfTypeDef ADC_Config;

/**
 * @brief 配置 MQ135 的 GPIO（PC3 模拟输入）
 */
static void Rheostat_ADC_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RHEOSTAT_ADC_GPIO_CLK_ENABLE();
    GPIO_InitStructure.Pin = RHEOSTAT_ADC_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStructure.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(RHEOSTAT_ADC_GPIO_PORT, &GPIO_InitStructure);
}

/**
 * @brief ADC + DMA 模式配置（单通道，连续转换，循环 DMA）
 */
static void Rheostat_ADC_Mode_Config(void)
{
    RHEOSTAT_ADC_DMA_CLK_ENABLE();
    DMA_Init_Handle.Instance = RHEOSTAT_ADC_DMA_STREAM;
    DMA_Init_Handle.Init.Direction = DMA_PERIPH_TO_MEMORY;
    DMA_Init_Handle.Init.PeriphInc = DMA_PINC_DISABLE;
    DMA_Init_Handle.Init.MemInc = DMA_MINC_ENABLE;          // 地址递增（此处数组只有一个元素，但保持通用）
    DMA_Init_Handle.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    DMA_Init_Handle.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    DMA_Init_Handle.Init.Mode = DMA_CIRCULAR;               // 循环模式
    DMA_Init_Handle.Init.Priority = DMA_PRIORITY_HIGH;
    DMA_Init_Handle.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    DMA_Init_Handle.Init.FIFOThreshold = DMA_FIFO_THRESHOLD_HALFFULL;
    DMA_Init_Handle.Init.MemBurst = DMA_MBURST_SINGLE;
    DMA_Init_Handle.Init.PeriphBurst = DMA_PBURST_SINGLE;
    DMA_Init_Handle.Init.Channel = RHEOSTAT_ADC_DMA_CHANNEL;

    HAL_DMA_Init(&DMA_Init_Handle);
    // 连接 DMA 句柄到 ADC 句柄
    __HAL_LINKDMA(&ADC_Handle, DMA_Handle, DMA_Init_Handle);
    // ------------------------- ADC 配置 -------------------------
    RHEOSTAT_ADC_CLK_ENABLE();

    ADC_Handle.Instance = RHEOSTAT_ADC;
    ADC_Handle.Init.ClockPrescaler = ADC_CLOCKPRESCALER_PCLK_DIV4;
    ADC_Handle.Init.Resolution = ADC_RESOLUTION_12B;
    ADC_Handle.Init.ScanConvMode = DISABLE;                 // 单通道，关闭扫描模式
    ADC_Handle.Init.ContinuousConvMode = ENABLE;            // 连续转换
    ADC_Handle.Init.DiscontinuousConvMode = DISABLE;
    ADC_Handle.Init.NbrOfDiscConversion = 0;
    ADC_Handle.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    ADC_Handle.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    ADC_Handle.Init.NbrOfConversion = RHEOSTAT_NOFCHANEL;   // 1个通道
    ADC_Handle.Init.DMAContinuousRequests = ENABLE;         // 使能 DMA 连续请求
    ADC_Handle.Init.EOCSelection = DISABLE;
    HAL_ADC_Init(&ADC_Handle);
    // ------------------------- 配置通道（MQ135 PC3） -------------------------
    ADC_Config.Channel = RHEOSTAT_ADC_CHANNEL;
    ADC_Config.Rank = 1;
    ADC_Config.SamplingTime = ADC_SAMPLETIME_56CYCLES;
    ADC_Config.Offset = 0;
    HAL_ADC_ConfigChannel(&ADC_Handle, &ADC_Config);

    HAL_ADC_Start_DMA(&ADC_Handle, (uint32_t*)ADC_ConvertedValue, RHEOSTAT_NOFCHANEL);
}

/**
 * @brief 对外初始化接口
 */
void ADCx_Init(void)
{
    Rheostat_ADC_GPIO_Config();
    Rheostat_ADC_Mode_Config();
}
