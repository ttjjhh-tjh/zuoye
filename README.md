电控组第一次作业

板卡：STM32F103C8T6（LQFP48，64 KB Flash / 20 KB RAM），HSE = 8 MHz，系统时钟 = 72 MHz 工具：STM32CubeMX 6.18.1 + STM32Cube FW_F1 V1.8.7；Keil MDK 5.43（Arm Compiler 6.24） 接线：PA13/SWDIO、PA14/SWCLK、GND、3V3

1-1  LED 500ms 闪烁（HAL_Delay 版）
位置：1-1/Core/Src/main.c 的 while(1) 内
操作；通过HAL_Delay(500) 阻塞延时
现象；实现亮 500ms、灭 500ms（周期 1s）

1-2 LED 500ms 闪烁（TIM2 时基，非阻塞）
位置；1-2/Core/Src/main.c 的 main函数前，while(1)内，main函数后
操作；Cubemax配置时基TIM2(PSC=71,ARR=999) 通过中断里 Time++计时，同时主循环比较 Time - last >= 500够了翻转电平并更新last
现象；实现亮 500ms、灭 500ms（周期 1s）

1-3 EXTI 按键控制 LED（20ms 软件消抖）
位置；1-3/Core/Src/main.c 的 main函数前，while(1)内，main函数后
操作；同1-2配置时基TIM2(PSC=71、ARR=999)，并配置PA0 → GPIO_EXTI0(GPIO_MODE_IT_FALLING,GPIO_PULLUP),通过 keyFlag的值判断按钮状态，主循环判断 Time - lastKeyTime > 20(消抖) ，再读引脚判断电平高低
现象；实现按下亮灯

============================================================

电控组第二次作业

板卡/工具：同第一次作业（STM32F103C8T6，72 MHz；CubeMX 6.18.1 + FW_F1 V1.8.7；Keil 5.43 AC6.24）

2-1 定时器中断消抖按键（题1，非阻塞）
位置；2-1/Core/Src/main.c 的 main函数前（KEY_Scan 与两个回调）、while(1)内（LED 输出）
接线；LED = PA5（高电平点亮），按键 = PA0（另一端接 GND，内部上拉）
操作；TIM2 配 PSC=71、ARR=999 → 1 ms 中断，中断里 Time++ 后调用 KEY_Scan()；四态状态机做 20 ms 消抖（0 空闲 → 1 按下待确认 → 2 已确认按住 → 3 松开待判定），
      短按（<1000 ms）在 ledmode 0/1（常灭/常亮）之间切换，长按（≥1000 ms）松手后进入 ledmode 2 快闪（每 100 ms 翻转），再长按退出并恢复 ledold
现象；上电常灭，短按切换常亮/常灭，长按 1 s 松手后 5 Hz 快闪，再长按退出
说明；全部判定在 1 ms 定时节拍内完成，主循环只按 ledmode 输出电平，全程无 HAL_Delay

2-2 PWM 呼吸灯与舵机驱动（题2）
位置；2-2/Core/Src/main.c 的 USER CODE BEGIN 2（启动 PWM）与 while(1) 内（每 10 ms / 20 ms 更新一次 CCR）
接线；LED = PB6（TIM4_CH1，高电平点亮）；舵机信号 = PA6（TIM3_CH1），舵机 5 V 独立供电并与板子 GND 共地
操作；呼吸灯：TIM4 配 PSC=71、ARR=999 → 1 kHz，ccr_led 每 10 ms 加 10，涨到 1000 后 step 取反，每 10 ms 减 10 降到 0，上升 1 s + 下降 1 s = 2 s 一个周期；
      舵机：TIM3 配 PSC=71、ARR=19999 → 50 Hz（20 ms），angle 每 20 ms 变 1°，0→180 后反向，180→0 循环，CCR = 500 + angle × 2000 / 180
现象；呼吸灯 2 秒由暗到亮再转暗循环；舵机约 3.6 秒从 0° 匀速转到 180°，再转回 0°
公式；计数时钟 = 72 MHz ÷ (PSC+1)；PWM 频率 = 72 MHz ÷ [(PSC+1)×(ARR+1)]；周期 = (PSC+1)×(ARR+1) ÷ 72 MHz；占空比 = CCR ÷ (ARR+1)；
      舵机 CCR = 500 + θ × 2000/180（θ 为角度），20 ms 周期下 CCR 数值等于高电平微秒数
说明；题目给的是占空比 5%~25%（1~5 ms），实际按 SG90 类舵机标准行程 0.5~2.5 ms（2.5%~12.5%）实现，避免超程堵转

2-3 ADC 采集电位器电压（题3）
位置；2-3/Core/Src/main.c 的 USER CODE BEGIN PV（定义变量）与 while(1) 内（每 500 ms 采样一次）
接线；三脚电位器（10 kΩ）两端分别接 3.3 V 和 GND，中间抽头 → PA0（ADC1_IN0）
操作；ADC1 单通道 IN0、12 位、采样时间 55.5 cycles、软件触发单次模式；每次采样依次调用 HAL_ADC_Start → HAL_ADC_PollForConversion(10 ms) → HAL_ADC_GetValue → HAL_ADC_Stop，
      再换算 voltage = adc_val × 3.3f / 4095
现象；转动旋钮 adc_val 在 0~4095 变化、voltage 在 0~3.3 V 变化，两端分别接近 0 和 4095
说明；ADC 时钟 = PCLK2 ÷ 6 = 12 MHz（≤14 MHz 上限）；演示时用 Keil 调试窗口的 Watch 观察 adc_val 与 voltage

------------------------------------------------------------

目录说明
1-1 / 1-2 / 1-3：第一次作业
2-1 / 2-2 / 2-3：第二次作业的题1 / 题2 / 题3
每个工程内：<工程>.ioc（CubeMX 配置）、Core/（main.c 及外设初始化）、Drivers/（HAL+CMSIS）、MDK-ARM/（Keil 工程）

编译说明
Keil 打开 MDK-ARM 下的 .uvprojx；新建工程默认选 ARM Compiler 5，本机只装了 AC6.24，需在 Options for Target → Target 改为 Use default compiler version 6
提交内容只含源码与工程配置，编译产物（Objects、*.axf、*.hex、*.uvguix.*）已由 .gitignore 排除
