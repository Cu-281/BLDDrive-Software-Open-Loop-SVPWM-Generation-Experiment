#include "stm32f10x.h" // Device header
#define ON 1
#define OFF 0
void led_Init(void){
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	GPIO_InitTypeDef GPIOInitStructre;	
	GPIOInitStructre.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIOInitStructre.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3;
	GPIOInitStructre.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIOInitStructre);
	
	GPIO_SetBits(GPIOA,GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3);
	
	
}

void led_control(uint16_t x,uint8_t onoroff){
	switch(x){
		case 1:x = GPIO_Pin_1; break;
		case 2:x = GPIO_Pin_2; break;
		case 3:x = GPIO_Pin_3; break;
		default:return;
	}
	if(onoroff == ON){
		GPIO_ResetBits(GPIOA,x);
	}
	else{
		GPIO_SetBits(GPIOA,x);
	}
}
void led_turn(uint16_t x){
	switch(x){
		case 1:x = GPIO_Pin_1; break;
		case 2:x = GPIO_Pin_2; break;
		case 3:x = GPIO_Pin_3; break;
		default:return;
	}
	if(GPIO_ReadOutputDataBit(GPIOA,x) == 1){
		GPIO_ResetBits(GPIOA,x);
	}
	else if(GPIO_ReadOutputDataBit(GPIOA,x) == 0){
		GPIO_SetBits(GPIOA,x);
	}		
}
void led_turn1(uint16_t x){
    switch(x){
        case 1: x = GPIO_Pin_1; break; // 1对应PA1（LED1）
        case 2: x = GPIO_Pin_2; break; // 2对应PA2（LED2）
        default: return;
    }
    // 读取当前电平，直接取反
    GPIO_WriteBit(GPIOA, x, (BitAction)!GPIO_ReadOutputDataBit(GPIOA, x));
}
		