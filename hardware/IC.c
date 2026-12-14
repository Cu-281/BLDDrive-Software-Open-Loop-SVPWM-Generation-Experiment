#include "stm32f10x.h"                  // Device header
#include "IC.h"
#include "gpio_options.h"
void IC_Init(void)
{
	self_gpioinit(GPIOA,1<<6,GPIO_Mode_IPU,GPIO_Speed_50MHz);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE);
	
	TIM_InternalClockConfig(TIM3);
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructre;
	TIM_TimeBaseInitStructre.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructre.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructre.TIM_Period = 65535;
	TIM_TimeBaseInitStructre.TIM_Prescaler = 71;
	TIM_TimeBaseInit(TIM3,&TIM_TimeBaseInitStructre);
	
	TIM_ICInitTypeDef IC_Initer;
	IC_Initer.TIM_Channel = TIM_Channel_1;
	IC_Initer.TIM_ICFilter = 0xF;
	IC_Initer.TIM_ICPolarity = TIM_ICPolarity_Rising;
	IC_Initer.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	IC_Initer.TIM_ICSelection = TIM_ICSelection_DirectTI;
	TIM_PWMIConfig(TIM3,&IC_Initer);
	
	TIM_SelectInputTrigger(TIM3,TIM_TS_TI1FP1);
	TIM_SelectSlaveMode(TIM3,TIM_SlaveMode_Reset);
	TIM_Cmd(TIM3,ENABLE);
}

uint32_t IC_GetFreq(void)
{
	return 1000000 / TIM_GetCapture1(TIM3);
}

uint32_t IC_GetDuty(void)
{
	return TIM3->CCR2*100 / TIM3->CCR1;
}
