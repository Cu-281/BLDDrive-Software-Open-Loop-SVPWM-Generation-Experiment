#ifndef __ENGINE_H
#define __ENGINE_H
#include "stm32f10x.h"
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>

#ifndef MAX_ENGINE_NUM
    #define MAX_ENGINE_NUM 4
#endif

#if MAX_ENGINE_NUM <= 0
#error "[ENGINE Config]: MAX_ENGINE_NUM must be greater than 0."
    #elif MAX_ENGINE_NUM > 4
#error "[ENGINE Config]: MAX_ENGINE_NUM exceeds hardware limit (Max=4)."
#endif

typedef struct Private_Engine_Typedef Engine_Typedef;

typedef void (*pwm_set_compare)(uint32_t compare);

/* 时基回调：返回当前定时器计数（单调递增，允许回绕）。
 * 用于 ZERO 对齐检查：若进入 ZERO 时 CNT 已 ≥ t0，
 * 本周期首个 V1a 起点已错过，放弃输出、保持零态等下个 ZERO。 */
typedef uint32_t (*timebase_get_t)(void);

typedef struct{
    GPIO_TypeDef* port;
    uint16_t pinmask;
} GPIO_Pin;

typedef struct {
    uint32_t BSRR_A;
    uint32_t BSRR_B;
    uint32_t BSRR_C;
} BSRR_Mask;

typedef struct{
    GPIO_Pin* GPIO_A;
    GPIO_Pin* GPIO_B;
    GPIO_Pin* GPIO_C;
    pwm_set_compare tim_set_compare;
    timebase_get_t  tim_get_counter;    /* 可选，NULL 则跳过对齐检查 */

    /* 八个基向量：1=上桥导通，0=下桥导通。
     * 0..5 = 六个非零电压矢量，按电角度递增
     * 6    = 全下桥零矢量（安全零态）
     * 7    = 全上桥零矢量（预留） */
    uint8_t Masks[8][3];

    uint32_t arr;        /* 周期 = arr + 1 tick */
    uint32_t deadtime;   /* 死区计数：物理时间 ≥ 驱动最小死区，
                          * 且 ≥ CC ISR 最坏响应 + 执行时间；
                          * 要求 arr + 1 > 4 * deadtime */
} Engine_Cfg_Typedef;

Engine_Typedef* Engine_Init(Engine_Cfg_Typedef* cfg, uint16_t cut);

void Engine_Set_MF_Dir(Engine_Typedef* Engine, uint32_t dir);

void Engine_Set_Vol(Engine_Typedef* Engine, uint32_t compare);

void Engine_TIM_ZERO_Handler(Engine_Typedef* Engine);

void Engine_TIM_CC_Handler(Engine_Typedef* Engine);

#endif