#include "engine.h"

#define ENGINE_CCR_INVALID   0xFFFFFFFFu

/* 段语义：每段记录"本段应用的向量"和"本段结束的绝对时刻" */
typedef struct {
    BSRR_Mask mask;   /* 本段应用向量 */
    uint32_t  ccr;    /* 本段结束时刻（绝对，相对周期起点） */
} VectorChange_Statu;

struct Private_Engine_Typedef{
    BSRR_Mask Base_Vectors[8];

    /* 状态表（段语义）：
     *   s0: V1a 段，end = t0 + h1
     *   s1: 零段（死区），end = +d
     *   s2: V2 段，end = +ccr2
     *   s3: 零段（死区），end = +d
     *   s4: V1b 段，end = +h1b
     *   s5: 尾零段，end = INVALID（切回零后冻结，等 ZERO 重装）
     * 首段 0（[0, t0)）不进表，由 ZERO 单独用 t0 启动。 */
    VectorChange_Statu VectorChange_Status[6];

    pwm_set_compare tim_set_compare;
    timebase_get_t  tim_get_counter;
    uint16_t cut;
    uint8_t  statu;      /* 0..5；s5 执行后变 6，冻结 */
    uint32_t ccrsum;
    uint32_t deadtime;
    uint32_t arr;
    uint32_t t0;         /* 首段零向量结束时刻 = V1a 起始时刻 */
    bool     Enabled;
};

static Engine_Typedef EngineList[MAX_ENGINE_NUM];
static uint8_t ENGINE_NUM = 0;

/* ---------------------------------------------------------------------- */

static inline void set_BSRR(BSRR_Mask m){
    GPIOA->BSRR = m.BSRR_A;
    GPIOB->BSRR = m.BSRR_B;
    GPIOC->BSRR = m.BSRR_C;
}

static inline void bsr_or_pin(BSRR_Mask* m, GPIO_TypeDef* port,
                              uint16_t pinmask, uint8_t high)
{
    uint32_t v = high ? (uint32_t)pinmask : ((uint32_t)pinmask << 16);
    if      (port == GPIOA) m->BSRR_A |= v;
    else if (port == GPIOB) m->BSRR_B |= v;
    else if (port == GPIOC) m->BSRR_C |= v;
}

/* 全周期降级：所有段均为零向量 + INVALID，本周期零输出、无 CC 中断 */
static inline void set_zero_only(Engine_Typedef* E)
{
    for (int i = 0; i < 6; i++){
        E->VectorChange_Status[i].mask = E->Base_Vectors[6];
        E->VectorChange_Status[i].ccr  = ENGINE_CCR_INVALID;
    }
    E->t0 = 0;   /* 让 ZERO 对齐检查 CNT>=0 必然失败 → 走降级分支 */
}
/* ---------------------------------------------------------------------- */
/* 初始化                                                                  */
/* ---------------------------------------------------------------------- */

Engine_Typedef* Engine_Init(Engine_Cfg_Typedef* cfg, uint16_t cut)
{
    if (cfg == NULL || cfg->tim_set_compare == NULL)         return NULL;
    if (cfg->GPIO_A == NULL || cfg->GPIO_B == NULL
        || cfg->GPIO_C == NULL)                              return NULL;
    if (ENGINE_NUM >= MAX_ENGINE_NUM)                        return NULL;
    if (cut == 0 || cfg->arr == 0 || cfg->deadtime == 0)     return NULL;
    if (cfg->arr + 1u <= 4u * cfg->deadtime)                 return NULL;

    Engine_Typedef* E = &EngineList[ENGINE_NUM];
    GPIO_Pin* cfgpins[3] = {cfg->GPIO_A, cfg->GPIO_B, cfg->GPIO_C};

    for (int i = 0; i < 8; i++){
        E->Base_Vectors[i].BSRR_A = 0;
        E->Base_Vectors[i].BSRR_B = 0;
        E->Base_Vectors[i].BSRR_C = 0;
        for (int z = 0; z < 3; z++){
            bsr_or_pin(&E->Base_Vectors[i],
                       cfgpins[z]->port,
                       cfgpins[z]->pinmask,
                       cfg->Masks[i][z]);       /* 值判断 */
        }
    }

    E->cut             = cut;
    E->Enabled         = true;
    E->tim_set_compare = cfg->tim_set_compare;
    E->tim_get_counter = cfg->tim_get_counter;  /* 可为 NULL */
    E->arr             = cfg->arr;
    E->deadtime        = cfg->deadtime;
    E->ccrsum          = 0;
    E->statu           = 0;

    set_zero_only(E);
    set_BSRR(E->Base_Vectors[6]);                /* 上电落安全零态 */

    ENGINE_NUM++;
    return E;
}

/* ---------------------------------------------------------------------- */
/* 设置方向：段语义，一次算完所有段的 mask 与结束时刻                        */
/* ---------------------------------------------------------------------- */

void Engine_Set_MF_Dir(Engine_Typedef* E, uint32_t dir)
{
    if (E == NULL || !E->Enabled) return;

    if (E->ccrsum == 0){
        set_zero_only(E);
        return;
    }

    const uint32_t total  = 6u * E->cut;
    const uint32_t idx    = (dir % total) / E->cut;
    const uint32_t frac   =  dir % total % E->cut;

    const BSRR_Mask V1   = E->Base_Vectors[idx];
	const BSRR_Mask V2   = E->Base_Vectors[(idx + 1u) % 6u];
    const BSRR_Mask ZERO = E->Base_Vectors[6];

    const uint32_t ccr1   = (E->ccrsum * (E->cut - frac)) / E->cut;
    const uint32_t ccr2   =  E->ccrsum - ccr1;
    const uint32_t d      =  E->deadtime;
    const uint32_t period =  E->arr + 1u;

    /* ---------------- 路径判定：保证每个保留段 >= d ---------------- */
    enum { P_ZERO, P_V1_ONLY, P_V2_ONLY, P_ASYM, P_NORMAL } path;
    uint32_t used;

    if (ccr2 < d){
        if (ccr1 < d){          path = P_ZERO;   used = 0; }
        else {
            path = P_V1_ONLY;
            used = (ccr1 >= 2u * d) ? (ccr1 + d) : ccr1;
        }
    } else if (ccr1 < d){
        path = P_V2_ONLY;  used = ccr2;
    } else if (ccr1 < 2u * d){
        path = P_ASYM;     used = ccr1 + ccr2 + d;
    } else {
        path = P_NORMAL;   used = ccr1 + ccr2 + 2u * d;
    }

    /* 兜底：总长装不下（t0 < d）→ 零输出 */
    if (path == P_ZERO || used + 2u * d > period){
        set_zero_only(E);
        return;
    }

    const uint32_t t0 = (period - used) / 2u;   /* 首段 0 结束，>= d */
    uint32_t t = t0;

    switch (path){
    case P_NORMAL: {
        const uint32_t h1  = ccr1 / 2u;
        const uint32_t h1b = ccr1 - h1;         /* >= h1 >= d */
        E->VectorChange_Status[0].mask = V1;
        E->VectorChange_Status[0].ccr  = t + h1;  t += h1;
        E->VectorChange_Status[1].mask = ZERO;
        E->VectorChange_Status[1].ccr  = t + d;   t += d;
        E->VectorChange_Status[2].mask = V2;
        E->VectorChange_Status[2].ccr  = t + ccr2;t += ccr2;
        E->VectorChange_Status[3].mask = ZERO;
        E->VectorChange_Status[3].ccr  = t + d;   t += d;
        E->VectorChange_Status[4].mask = V1;
        E->VectorChange_Status[4].ccr  = t + h1b; t += h1b;
        E->VectorChange_Status[5].mask = ZERO;
        E->VectorChange_Status[5].ccr  = ENGINE_CCR_INVALID;
        break;
    }
    case P_ASYM: {
        E->VectorChange_Status[0].mask = V1;
        E->VectorChange_Status[0].ccr  = t + ccr1; t += ccr1;
        E->VectorChange_Status[1].mask = ZERO;
        E->VectorChange_Status[1].ccr  = t + d;    t += d;
        E->VectorChange_Status[2].mask = V2;
        E->VectorChange_Status[2].ccr  = t + ccr2; t += ccr2;
        E->VectorChange_Status[3].mask = ZERO;
        E->VectorChange_Status[3].ccr  = ENGINE_CCR_INVALID;
        E->VectorChange_Status[4].mask = ZERO;
        E->VectorChange_Status[4].ccr  = ENGINE_CCR_INVALID;
        E->VectorChange_Status[5].mask = ZERO;
        E->VectorChange_Status[5].ccr  = ENGINE_CCR_INVALID;
        break;
    }
    case P_V1_ONLY: {
        /*if (ccr1 >= 2u * d){
            const uint32_t h1  = ccr1 / 2u;
            const uint32_t h1b = ccr1 - h1;
            E->VectorChange_Status[0].mask = V1;
            E->VectorChange_Status[0].ccr  = t + h1;  t += h1;
            E->VectorChange_Status[1].mask = ZERO;
            E->VectorChange_Status[1].ccr  = t + d;   t += d;
            E->VectorChange_Status[2].mask = V1;
            E->VectorChange_Status[2].ccr  = t + h1b; t += h1b;
            E->VectorChange_Status[3].mask = ZERO;
            E->VectorChange_Status[3].ccr  = ENGINE_CCR_INVALID;
        } else {
            E->VectorChange_Status[0].mask = V1;
            E->VectorChange_Status[0].ccr  = t + ccr1; t += ccr1;
            E->VectorChange_Status[1].mask = ZERO;
            E->VectorChange_Status[1].ccr  = ENGINE_CCR_INVALID;
        }*/
		E->VectorChange_Status[0].mask = V1;
        E->VectorChange_Status[0].ccr  = t + ccr1; t += ccr1;
        E->VectorChange_Status[1].mask = ZERO;
        E->VectorChange_Status[1].ccr  = ENGINE_CCR_INVALID;
        E->VectorChange_Status[2].mask = ZERO; E->VectorChange_Status[2].ccr = ENGINE_CCR_INVALID;
        E->VectorChange_Status[3].mask = ZERO; E->VectorChange_Status[3].ccr = ENGINE_CCR_INVALID;
        E->VectorChange_Status[4].mask = ZERO; E->VectorChange_Status[4].ccr = ENGINE_CCR_INVALID;
        E->VectorChange_Status[5].mask = ZERO; E->VectorChange_Status[5].ccr = ENGINE_CCR_INVALID;
        break;
    }
    case P_V2_ONLY: {
        E->VectorChange_Status[0].mask = V2;
        E->VectorChange_Status[0].ccr  = t + ccr2; t += ccr2;
        E->VectorChange_Status[1].mask = ZERO;
        E->VectorChange_Status[1].ccr  = ENGINE_CCR_INVALID;
        E->VectorChange_Status[2].mask = ZERO; E->VectorChange_Status[2].ccr = ENGINE_CCR_INVALID;
        E->VectorChange_Status[3].mask = ZERO; E->VectorChange_Status[3].ccr = ENGINE_CCR_INVALID;
        E->VectorChange_Status[4].mask = ZERO; E->VectorChange_Status[4].ccr = ENGINE_CCR_INVALID;
        E->VectorChange_Status[5].mask = ZERO; E->VectorChange_Status[5].ccr = ENGINE_CCR_INVALID;
        break;
    }
    default:
        set_zero_only(E);
        return;
    }

    E->t0 = t0;
}
/* ---------------------------------------------------------------------- */
/* 设置总幅值                                                              */
/* ---------------------------------------------------------------------- */

void Engine_Set_Vol(Engine_Typedef* E, uint32_t compare)
{
    if (E == NULL || !E->Enabled) return;

    uint32_t vmin = E->cut;
    uint32_t vmax = E->arr + 1u - 4u * E->deadtime;

    if (compare < vmin){ E->ccrsum = 0; return; }
    if (compare > vmax) compare = vmax;
    E->ccrsum = compare;
}

/* ---------------------------------------------------------------------- */
/* ZERO：应用零向量 + 写首段结束时刻 t0 + 复位 statu                       */
/* ---------------------------------------------------------------------- */

void Engine_TIM_ZERO_Handler(Engine_Typedef* E)
{
    if (E == NULL || !E->Enabled) return;
    set_BSRR(E->Base_Vectors[6]);       /* 周期起点：安全零态 */
    E->statu = 0;
	
    /* 零输出或对齐失败：本周期无 CC 中断，保持零态等下个 ZERO */
    if (E->ccrsum == 0){
        E->tim_set_compare(ENGINE_CCR_INVALID);
        return;
    }
    if (E->tim_get_counter != NULL &&
        E->tim_get_counter() >= E->t0){
        E->tim_set_compare(ENGINE_CCR_INVALID);
        return;
    }

    E->tim_set_compare(E->t0);          /* V1a 起始时刻 */
}

/* ---------------------------------------------------------------------- */
/* CC：应用本段 mask，装载本段结束时刻，推进 statu                          */
/* ---------------------------------------------------------------------- */

void Engine_TIM_CC_Handler(Engine_Typedef* E)
{
    if (E == NULL || !E->Enabled) return;
    if (E->statu >= 6) return;          /* 防御，正常不会进 */

    set_BSRR(E->VectorChange_Status[E->statu].mask);
    E->tim_set_compare(E->VectorChange_Status[E->statu].ccr);
    E->statu++;
    /* s5 装载 INVALID 后本周期冻结；下一周期 ZERO 复位 statu=0 */
}
