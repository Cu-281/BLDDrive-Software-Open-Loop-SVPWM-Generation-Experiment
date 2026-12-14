#include "stm32f10x.h"                  // Device header
#include "pwm.h"
#include "Delay.h"
#include "gpio_options.h"
void Moto_Init(void){
	pwm_init(99,71);
	self_gpioinit(GPIOB,(1<<10)|(1<<11),GPIO_Mode_Out_PP,GPIO_Speed_50MHz);
}
void Moto_speed(int speed){
	if(speed > 100){speed = 100;}
	else if(speed < -100){speed = -100;}
	GPIOB->BSRR = (speed > 0) ? (1<<10)<<16|(1<<11) : (1<<11)<<16|(1<<10);
	uint32_t pulse = (speed >= 0) ? speed : -speed;
	//pulse = (pulse*7200)/100;
	Change_Pulse(pulse);
}
void Moto1_Init(void){
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructre;
	TIM_TimeBaseInitStructre.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructre.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructre.TIM_Period = 99;
	TIM_TimeBaseInitStructre.TIM_Prescaler = 71;
	TIM_TimeBaseInit(TIM3,&TIM_TimeBaseInitStructre);
	
	TIM_OCInitTypeDef TIM_OCInitStructre;
	TIM_OCStructInit(&TIM_OCInitStructre);
	TIM_OCInitStructre.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructre.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructre.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructre.TIM_Pulse = 0;
	TIM_OC1Init(TIM3,&TIM_OCInitStructre);
	
	GPIO_InitTypeDef GPIO_InitStructre;
	GPIO_InitStructre.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructre.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStructre.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructre);
	
	TIM_Cmd(TIM3,ENABLE);
	self_gpioinit(GPIOB,(1<<1)|(1<<0),GPIO_Mode_Out_PP,GPIO_Speed_50MHz);
}
void Moto1_speed(int speed){
	if(speed > 100){speed = 100;}
	else if(speed < -100){speed = -100;}
	GPIOB->BSRR = (speed > 0) ? (1<<0)<<16|(1<<1) : (1<<1)<<16|(1<<0);
	uint32_t pulse = (speed >= 0) ? speed : -speed;
	//pulse = (pulse*7200)/100;
	TIM3->CCR1 = pulse;
}
void Car_control(int line_vel,int angular_vel){
	int left_vel = 0;
	int right_vel = 0;
	if(line_vel - angular_vel < -100){
		left_vel = -100;
		right_vel = -100 + 2*angular_vel;
	}
	else if(line_vel + angular_vel > 100){
		left_vel = 100 - 2*angular_vel;
		right_vel = 100;
	}
	else{
		left_vel = line_vel - angular_vel;
		right_vel = line_vel + angular_vel;
	}
	Moto_speed(left_vel);
	Moto1_speed(right_vel);
}
