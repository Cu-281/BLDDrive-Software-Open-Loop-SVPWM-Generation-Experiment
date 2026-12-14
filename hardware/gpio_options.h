#ifndef __GPIO_OPTIONS_H
#define __GPIO_OPTIONS_H
#include "stm32f10x.h"                  // Device header

void self_gpioinit(GPIO_TypeDef *GPIOx, uint16_t pinMask,
		GPIOMode_TypeDef mode,GPIOSpeed_TypeDef speed);



#endif
