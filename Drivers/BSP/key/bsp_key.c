#include ".\key\bsp_key.h" 


void Key_GPIO_Config(void)

{

    GPIO_InitTypeDef GPIO_InitStructure;

    KEY1_GPIO_CLK_ENABLE();

    KEY2_GPIO_CLK_ENABLE();

    /*选择按键的引脚*/	

    GPIO_InitStructure.Pin = KEY1_PIN; 



    /*设置引脚为输入模式*/

    GPIO_InitStructure.Mode = GPIO_MODE_INPUT; 


    /*设置引脚不上拉也不下拉*/

    GPIO_InitStructure.Pull = GPIO_NOPULL;

    /*使用上面的结构体初始化按键*/

    HAL_GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    /*选择按键的引脚*/

    GPIO_InitStructure.Pin = KEY2_PIN; 


    /*使用上面的结构体初始化按键*/

    HAL_GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);

 
}


uint8_t Key_Scan(GPIO_TypeDef* GPIOx,uint16_t GPIO_Pin)

{			

	/*检测是否有按键按下 */

	if(HAL_GPIO_ReadPin(GPIOx,GPIO_Pin) == KEY_ON )  

	{	 

		/*等待按键释放 */

		while(HAL_GPIO_ReadPin(GPIOx,GPIO_Pin) == KEY_ON);   

		return 	KEY_ON;	 

	}

	else

		return KEY_OFF;

}
