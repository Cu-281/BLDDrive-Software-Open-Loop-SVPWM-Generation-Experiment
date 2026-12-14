#include "HW_config.h"
#define Port GPIOA
#define IO_A GPIO_Pin_0
#define IO_B GPIO_Pin_1
#define IO_C GPIO_Pin_2
#define ARR 8999

void Clock_Config(void){
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1,ENABLE);
	//RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
}

void GPIO_Config(void){
	GPIO_InitTypeDef IO;
	IO.GPIO_Mode = GPIO_Mode_Out_PP;
	IO.GPIO_Pin = IO_A | IO_B | IO_C;
	IO.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(Port,&IO);
}

void TimeBase_Config(void){
	TIM_TimeBaseInitTypeDef TB;
	TB.TIM_ClockDivision = TIM_CKD_DIV1;
	TB.TIM_CounterMode = TIM_CounterMode_Up;
	TB.TIM_Period = ARR;
	TB.TIM_Prescaler = 0;
	TB.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM1,&TB);
	TIM_ITConfig(TIM1,TIM_IT_CC1,ENABLE);
}

void TIM_OC_Config(void){
	TIM_OCInitTypeDef OC;
	TIM_OCStructInit(&OC);
	TIM_OC1Init(TIM1,&OC);
	TIM_ITConfig(TIM1,TIM_IT_Update,ENABLE);
}

void NVIC_Config(void){
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	
	NVIC_InitTypeDef nvic;
	nvic.NVIC_IRQChannel = TIM1_CC_IRQn;
	nvic.NVIC_IRQChannelCmd = ENABLE;
	nvic.NVIC_IRQChannelPreemptionPriority = 0;
	nvic.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&nvic);
	
	nvic.NVIC_IRQChannel = TIM1_UP_IRQn;
	NVIC_Init(&nvic);
}

static inline uint32_t get_CNT(void){
	return TIM1->CNT;
}

static inline void set_CCR(uint32_t ccr){
	TIM1->CCR1 = ccr;
}

Engine_Typedef* BLDC1 = NULL;

void Engine_Config(void){
	GPIO_Pin A = {.port = Port,.pinmask = IO_A},B = {.port = Port,.pinmask = IO_B},C = {.port = Port,.pinmask = IO_C};
	Engine_Cfg_Typedef BLDCcfg = {
		.arr = ARR,
		.deadtime = 150,
		.GPIO_A = &A,
		.GPIO_B = &B,
		.GPIO_C = &C,
		.Masks = {
					{1, 0, 0},   /* 0: 100  A上，B下，C下 */
					{1, 1, 0},   /* 1: 110  A上，B上，C下 */
					{0, 1, 0},   /* 2: 010  A下，B上，C下 */
					{0, 1, 1},   /* 3: 011  A下，B上，C上 */
					{0, 0, 1},   /* 4: 001  A下，B下，C上 */
					{1, 0, 1},   /* 5: 101  A上，B下，C上 */
					{0, 0, 0},   /* 6: 000  全下桥零态 */
					{1, 1, 1}    /* 7: 111  全上桥零态，预留 */
				 },
		.tim_get_counter = get_CNT,
		.tim_set_compare = set_CCR
	};
	BLDC1 = Engine_Init(&BLDCcfg,BLDC_CUT);
}

void HW_Init(void){
	Clock_Config();
	GPIO_Config();
	TimeBase_Config();
	TIM_OC_Config();
	NVIC_Config();
	Engine_Config();
	TIM_Cmd(TIM1,ENABLE);
}
