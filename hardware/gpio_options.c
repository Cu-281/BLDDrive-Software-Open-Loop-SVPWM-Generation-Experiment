#include "stm32f10x.h"                  // Device header

void self_gpioinit(GPIO_TypeDef *GPIOx, uint16_t pinMask,
					GPIOMode_TypeDef mode,
					GPIOSpeed_TypeDef speed)
/*方便的使能gpio口，注意pinMask需要传入引脚状态整数，16位二进制数每位1代表激活，
必须转成十进制/十六进制整数，或用所有需激活引脚的宏做或（|）*/
{
	if(GPIOx == GPIOA) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	else if(GPIOx == GPIOB) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	else if(GPIOx == GPIOC) RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructre;
	GPIO_InitStructre.GPIO_Mode = mode;
	GPIO_InitStructre.GPIO_Pin = pinMask;
	GPIO_InitStructre.GPIO_Speed = speed;
	GPIO_Init(GPIOx,&GPIO_InitStructre);
}