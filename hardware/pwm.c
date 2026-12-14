#include "stm32f10x.h"                  // Device header
void pwm_init(uint32_t arr,uint32_t psc)
//方便的使能引脚和TIM并将引脚用作pwm输出
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructre;
	TIM_TimeBaseInitStructre.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructre.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructre.TIM_Period = arr;
	TIM_TimeBaseInitStructre.TIM_Prescaler = psc;
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseInitStructre);
	
	TIM_OCInitTypeDef TIM_OCInitStructre;
	TIM_OCStructInit(&TIM_OCInitStructre);
	TIM_OCInitStructre.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructre.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructre.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructre.TIM_Pulse = 0;
	TIM_OC1Init(TIM2,&TIM_OCInitStructre);
	
	GPIO_InitTypeDef GPIO_InitStructre;
	GPIO_InitStructre.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructre.GPIO_Pin = GPIO_Pin_0;
	GPIO_InitStructre.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructre);
	
	TIM_Cmd(TIM2,ENABLE);
}
void Change_Pulse(int P)
{
	//TIM_SetCompare1(TIM2,P);
	TIM2->CCR1 = P;
}
void Change_psc(int psc)
{
	TIM2->PSC = psc;
}
