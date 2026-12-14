#include "stm32f10x.h"
extern void ControlLoop(void);
volatile static uint32_t GLOBLE_TIME = 0;/*毫秒级全局时间戳*/
/*获取全局时间戳*/
uint32_t Get_time(void)
{
	return GLOBLE_TIME;
}
/*中断服务：时间戳自增*/
void SysTick_Handler(void)
{
	GLOBLE_TIME++;
	ControlLoop();
}
/*初始化全局时间戳和中断*/
void time_init(void)
{
	while(SysTick_Config(72000)){}
	NVIC_SetPriority(SysTick_IRQn,0x0F);
}
/**
  * @brief  微秒级延时
  * @param  xus 延时时长，范围：0~233015
  * @retval 无
  */
void Delay_us(uint32_t xus)
{
	uint32_t load = SysTick->LOAD;
	uint32_t val = SysTick->VAL;
	uint32_t ctrl = SysTick->CTRL;
	uint32_t l = 72 * xus;
	uint32_t s = l % load;
	SysTick->LOAD = l;				//设置定时器重装值
	SysTick->VAL = 0x00;					//清空当前计数值
	SysTick->CTRL = 0x00000005;				//设置时钟源为HCLK，启动定时器
	while(!(SysTick->CTRL & 0x00010000));	//等待计数到0
	SysTick->CTRL = 0x00000004;				//关闭定时器
	SysTick->LOAD = load;
	GLOBLE_TIME += l / load;
	if(s > val)
	{
		GLOBLE_TIME+=1;
		SysTick->VAL = (load-(s-val));
		
	}
	else
	{
		SysTick->VAL = val-s;
		
	}
	(void)SysTick->CTRL;
	SysTick->CTRL = ctrl;
}

/**
  * @brief  毫秒级延时
  * @param  xms 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_ms(uint32_t xms)
{
	while(xms--)
	{
		Delay_us(1000);
	}
}
 
/**
  * @brief  秒级延时
  * @param  xs 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_s(uint32_t xs)
{
	while(xs--)
	{
		Delay_ms(1000);
	}
} 