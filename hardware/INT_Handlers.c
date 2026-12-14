#include "INT_Handlers.h"
#include "stm32f10x.h"                  // Device header
#include "Engine.h"
#include "HW_config.h"
extern Engine_Typedef* BLDC1;
extern uint32_t dir,add_tick,tick;
extern int32_t step;
void TIM1_CC_IRQHandler(void){
	if(TIM_GetITStatus(TIM1,TIM_IT_CC1)){
		TIM_ClearITPendingBit(TIM1,TIM_IT_CC1);
		Engine_TIM_CC_Handler(BLDC1);
	}
}

void TIM1_UP_IRQHandler(void){
	
	if(TIM_GetITStatus(TIM1,TIM_IT_Update)){
		#if INT_Dr
		tick++;
		if(tick >= add_tick){
			tick = 1;
			dir += step;
			Engine_Set_MF_Dir(BLDC1,dir);
		}
		#endif
		TIM_ClearITPendingBit(TIM1,TIM_IT_Update);
		Engine_TIM_ZERO_Handler(BLDC1);
	}
}