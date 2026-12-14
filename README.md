# 软件 SVPWM 无刷电机驱动（STM32F103）

基于 STM32F103C8T6 的**软件空间矢量 PWM（SVPWM）** 无刷电机（BLDC）驱动器。不依赖任何专用电机驱动芯片的波形生成功能，直接用两个定时器中断在普通 GPIO 上翻转三相桥，实现六步换向 + 电压矢量合成，能够平滑驱动无刷电机旋转、调速和换向。

> A software Space-Vector PWM (SVPWM) BLDC motor driver for STM32F103. Instead of using a dedicated motor-driver's waveform generator, it toggles a three-phase bridge on plain GPIO via two timer interrupts, implementing six-step commutation with voltage-space-vector synthesis — smoothly driving, speed-controlling and reversing a BLDC motor.

---

## 特性 / Features

- **纯软件 SVPWM**：仅用 `TIM1` 的 `Update` 与 `CC1` 两个中断，配合 `GPIO->BSRR` 直接翻转三相桥，无需硬件 PWM 死区外设。
- **六步换向 + 空间矢量合成**：6 个非零电压矢量 + 2 个零矢量，按电角度插值相邻矢量，输出等效旋转磁场。
- **双边对称调制**：把电压矢量拆成对称两段，降低电流谐波。
- **软件死区**：换向时插入零矢量死区，避免上下桥直通（`deadtime` 可配）。
- **安全兜底**：幅值过小 / 时间算不下 / 对齐失败时，整周期输出安全零态（全下桥）。
- **电压（幅值）与电角度（方向）独立可调**：`Engine_Set_Vol` / `Engine_Set_MF_Dir` 两个接口。
- **可移植**：底层硬件通过 `Engine_Cfg_Typedef` 注入（GPIO、比较/时基回调），核心算法与具体引脚解耦。

> - Pure-software SVPWM: only TIM1 Update + CC1 interrupts, toggling the bridge via GPIO->BSRR — no hardware dead-time peripheral needed.
> - Six-step commutation + space-vector synthesis: 6 active + 2 zero voltage vectors, interpolating adjacent vectors by electrical angle.
> - Symmetric (double-sided) modulation to reduce current harmonics.
> - Software dead-time (configurable) inserted between commutations to prevent shoot-through.
> - Safety fallback: whole period outputs a safe zero state (all low-side) when amplitude is too small / timing doesn't fit / alignment fails.
> - Independently adjustable voltage amplitude and electrical angle via `Engine_Set_Vol` / `Engine_Set_MF_Dir`.
> - Portable: hardware injected through `Engine_Cfg_Typedef` (GPIO, compare/timebase callbacks); the core algorithm is decoupled from specific pins.

---

## 硬件 / Hardware

- **主控 MCU**：STM32F103C8T6（72 MHz，标准外设库 STDPeriph）
- **驱动板**：基于 **MS8313** 的 **SimpleFOC v1.0**（三相半桥驱动，`IN_A/IN_B/IN_C` 由 MCU 直接控制）
- **电机**：无传感器无刷电机（无霍尔、无编码器，开环六步驱动）

### 接线 / Wiring

| 功能 Function | MCU 引脚 Pin |
|---|---|
| 三相桥 A 上桥 / Bridge A | PA0 |
| 三相桥 B 上桥 / Bridge B | PA1 |
| 三相桥 C 上桥 / Bridge C | PA2 |

> 三相桥由 `PA0/PA1/PA2` 直连 MS8313 的三个输入，`1=上桥导通、0=下桥导通`。地线需共地。

---

## 工作原理 / How It Works

### 1. 空间矢量合成

每个 PWM 周期（8 kHz）内，把目标电角度 `dir` 分解为**两个相邻电压矢量**的加权时间片：

```
V1 = Base_Vectors[idx]          // 扇区 idx
V2 = Base_Vectors[(idx+1) % 6]  // 下一个扇区
ccr1 = ccrsum * (cut - frac) / cut   // V1 作用时间
ccr2 = ccrsum - ccr1                 // V2 作用时间
```

其中 `cut = 1024` 决定角度分辨率，`ccrsum`（由 `Engine_Set_Vol` 设定）决定电压幅值。

### 2. 段语义状态机（双边对称调制）

一个周期被切成最多 6 段：

```
零段(首) → V1a → 零(死区) → V2 → 零(死区) → V1b → 尾零段
```

- `TIM1_UP_IRQHandler`（周期溢出）→ `Engine_TIM_ZERO_Handler`：周期起点落零矢量，装载首段结束时刻 `t0`，并做对齐检查。
- `TIM1_CC_IRQHandler`（比较匹配）→ `Engine_TIM_CC_Handler`：应用当前段矢量、装载下一段结束时刻、推进状态机。

### 3. 关键参数 / Key Parameters

| 参数 Parameter | 值 Value | 说明 Description |
|---|---|---|
| 载波频率 PWM freq | ~8 kHz | `ARR=8999, PSC=0`, 72 MHz |
| 死区 deadtime | 150 tick | 换向时上下桥直通保护 |
| 角度分辨率 cut | 1024 | 每电角度扇区分 1024 份 |
| 电压幅值 voltage | 8500 | `Engine_Set_Vol(BLDC1, 8500)` 设定 |

---

## 编译与运行 / Build & Run

1. 用 **Keil MDK (uVision 5)** 打开 `project1.uvprojx`。
2. 芯片型号 `STM32F103C8`，标准外设库已在 `Libray/` 内。
3. 编译烧录后，上电即开始开环旋转（默认走 `SysTick` 路径的 `ControlLoop` 自动加速旋转）。

### 两种驱动路径 / Two Drive Paths

由 `HW_config.h` 中的 `INT_Dr` 宏切换：

- `INT_Dr = 0`（默认）：`SysTick_Handler → ControlLoop()`，在 `main.c` 中按 `step/100` 逐步加速电角度。
- `INT_Dr = 1`：在 `TIM1_UP` 中断内直接更新电角度。

---

## 性能与已知限制 / Performance & Known Limits

> ⚠️ 以下数据为个人粗略实测，**未经严谨标定**，仅供参考。

- **低速抖动**：极对数较少的电机，在极低速（每转数秒）时会有明显抖动（开环六步 + 无传感器 + 载波有限的固有现象）。
- **最高转速受极对数影响**：极对数越多，最高转速越低。
  - **2 极对（4 极）电机**：约可达**数十转/秒**。
  - **4 极对（8 极）电机**：约**十转/秒出头**。
- **测试电机**：单价十元以内的无减速器廉价电机（无霍尔、无编码器）。

> ⚠️ The figures below are rough personal measurements, **not rigorously calibrated**.

> - **Low-speed jitter**: motors with few pole pairs show visible jitter at very low speed (a few seconds per revolution) — an inherent trait of open-loop six-step + sensorless + limited carrier frequency.
> - **Top speed depends on pole pairs**: more pole pairs → lower top speed.
>   - **2 pole-pair (4-pole) motor**: roughly **tens of revolutions per second**.
>   - **4 pole-pair (8-pole) motor**: roughly **just over ten revolutions per second**.
> - **Test motors**: cheap sub-¥10 motors without gearboxes (no Hall sensors, no encoders).

---

## 代码结构 / Project Layout

```
├── Libray/              # STM32F10x 标准外设库
├── start/               # 启动文件与 core_cm3
├── system/              # Delay / SysTick 时间戳
├── user/                # 硬件配置 HW_config、中断入口、main
│   ├── HW_config.c      # TIM1 / NVIC / GPIO 配置 + 三相桥矢量表
│   ├── main.c           # 主流程 + ControlLoop
│   └── stm32f10x_it.c   # 异常处理模板
├── hardware/            # 外设驱动
│   ├── Engine.c/.h      # ★ 核心：软件 SVPWM 状态机
│   ├── motor.c/.h       # 直流电机 PWM 驱动 + 差速小车
│   ├── pwm.c/.h         # TIM2 硬件 PWM
│   ├── IC.c/.h          # TIM3 输入捕获（测频/占空比）
│   ├── remote.c/.h      # 红外遥控解码
│   ├── key.c/.h         # 按键扫描
│   ├── led.c/.h         # LED 控制
│   ├── OLED.c/.h        # 软件 I2C OLED 显示
│   └── gpio_options.c   # GPIO 初始化封装
└── Software_Algorithms/ # 控制算法
    └── pid.c/.h         # 位置式 PID（带积分/输出限幅）
```

核心驱动在 `hardware/Engine.c`（软件 SVPWM 状态机）与 `user/HW_config.c`（硬件矢量表与定时器配置）。

---

## 已知问题 / Known Issues

1. `main.c` 与 `INT_Handlers.c` 中 `dir`/`step` 的 `extern` 声明类型不完全一致（`uint32_t` vs `int32_t`），建议统一。
2. `Engine.c` 中 `frac == 0` 分支的 `BSRR_Mask V2 = ...` 为死代码（局部变量遮蔽外层，无实际作用），可删除。
3. `remote.c` 使用了 `TIM1_IRQHandler`（非标准中断名），与电机共用一个 TIM1 时会冲突。
4. `Delay_us` 会重写 SysTick 配置，可能干扰 `time_init()` 的 1ms 时基与 `ControlLoop` 节奏。
5. `Software_Algorithms.h` 为空文件，PID 代码当前未在 `main` 中实际调用。

---

## 许可证 / License

本项目采用 [MIT License](./LICENSE)。你可以自由使用、修改、分发，甚至商用，但需保留版权与许可声明。软件按"现状"提供，作者不对任何使用后果负责。

> Released under the [MIT License](./LICENSE). You are free to use, modify and redistribute (even commercially), provided you retain the copyright and license notice. The software is provided "AS IS" without warranty of any kind.

---

## 致谢 / Acknowledgements

- [SimpleFOC](https://simplefoc.com/) 开源无刷电机控制社区与 MS8313 驱动板生态
- STMicroelectronics 标准外设库（STDPeriph Library）
