#include "stm32f10x.h"                  // Device header
#include "remote.h"
#include "gpio_options.h"
static volatile uint32_t Data = 0x00000000;
static volatile uint32_t last_CCR = 0;
static volatile uint8_t is_getting_data = 0;
void infared_remote_init(void)
{
	self_gpioinit(GPIOA,(1<<8),GPIO_Mode_IPU,GPIO_Speed_50MHz);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1,ENABLE);
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructre;
	TIM_TimeBaseStructInit(&TIM_TimeBaseInitStructre);
	TIM_TimeBaseInitStructre.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructre.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructre.TIM_Period = 9999;
	TIM_TimeBaseInitStructre.TIM_Prescaler = 71;
	TIM_TimeBaseInit(TIM1,&TIM_TimeBaseInitStructre);
	
	TIM_ICInitTypeDef TIM_ICInitStructre;
	TIM_ICStructInit(&TIM_ICInitStructre);
	TIM_ICInitStructre.TIM_ICPolarity = TIM_ICPolarity_Falling;
	TIM_ICInit(TIM1,&TIM_ICInitStructre);
	
	TIM_ITConfig(TIM1,TIM_IT_CC1,ENABLE);
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitTypeDef NVIC_Init_Structre;
	NVIC_Init_Structre.NVIC_IRQChannel = TIM1_CC_IRQn;
	NVIC_Init_Structre.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init_Structre.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_Init_Structre.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&NVIC_Init_Structre);
	
	TIM_Cmd(TIM1,ENABLE);
}

uint32_t Get_Data(void)
{
	return Data;
}

void get_bit_data(void)
{
	uint32_t t = TIM1->CCR1 - last_CCR;
	if(t > 1000 && t < 1400)
	{
		Data = Data<<1;
	}
	else if(t >= 1400 && t < 1800)
	{
		Data |= 1;
		Data = Data<<1;
	}
}

void TIM1_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM1,TIM_IT_CC1) == 1)
	{
		if(is_getting_data)
		{
			get_bit_data();
			last_CCR = TIM1->CCR1;
		}
	}
}


