#include "stm32f10x.h"   // Device header
#include "HW_config.h"
#include "Delay.h"
extern Engine_Typedef* BLDC1;
uint32_t add_tick = 1;
uint32_t dir = BLDC_CUT;
int32_t step = 100;
uint16_t delay = 3906;
uint32_t tick = 0;
uint32_t speed_change_tick = 0;
uint32_t speed_change_delay = 10;
int main(void)
{
	HW_Init();
	time_init();
	Engine_Set_Vol(BLDC1,8500);
	Engine_Set_MF_Dir(BLDC1,128);
	while(1)
	{
		#if INT_Dr
		/*if(Get_time() - speed_change_tick > speed_change_delay){
			speed_change_tick = Get_time();
			if(add_tick > 1){add_tick-=1;}
			else if(speed_change_delay < 3000){speed_change_delay = 3000;}
			else if(step < 32){step++;}
			else{step = -step;}
		}*/
		add_tick = 3;
		#else
		/*tick++;
		dir += step;
		Engine_Set_MF_Dir(BLDC1,dir);
		Delay_us(speed_change_delay);
		if(step < 60 && tick >= 10000){tick = 0;step++;}*/
		/*if(Get_time() - speed_change_tick > speed_change_delay && step < 1000){
			speed_change_tick = Get_time();
			step++;
		}*/
		#endif
	}
}

void ControlLoop(void){
	tick++;
	if(tick >= add_tick){
		tick = 1;
		dir += step/100;
		if(step < 1000000){
			step++;
		}
		Engine_Set_MF_Dir(BLDC1,dir);
	}
}
