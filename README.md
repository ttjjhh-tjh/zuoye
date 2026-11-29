板卡：STM32F103C8T6（LQFP48，64 KB Flash / 20 KB RAM），HSE = 8 MHz，系统时钟 = 72 MHz 工具：STM32CubeMX 6.18.1 + STM32Cube FW_F1 V1.8.7；Keil MDK 5.43（Arm Compiler 6.24） 接线：PA13/SWDIO、PA14/SWCLK、GND、3V3

电控组第一次作业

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

电控组第二次作业


2-1 定时器中断消抖按键
位置；2-1/Core/Src/main.c 的 main函数前、while(1)内
操作；TIM2 配 PSC=71、ARR=999 → 1 ms 中断，中断里 Time++ 后调用 KEY_Scan()；四态状态机做 20 ms 消抖（0 空闲 → 1 按下待确认 → 2 已确认按住 → 3 松开待判定）， 短按（<1000 ms）在 ledmode 0/1（常灭/常亮）之间切换，长按（≥1000 ms）松手后进入 ledmode 2 快闪（每 100 ms 翻转），再长按退出并恢复 ledold 
现象；上电常灭，短按切换常亮/常灭，长按 1 s 松手后 5 Hz 快闪，再长按退出

2-2 PWM 呼吸灯与舵机驱动 
位置；2-2/Core/Src/main.c 的 USER CODE BEGIN 2与 while(1) 内
操作；呼吸灯：TIM4 配 PSC=71、ARR=999 → 1 kHz，ccr_led 每 10 ms 加 10，涨到 1000 后 step 取反，每 10 ms 减 10 降到 0，上升 1 s + 下降 1 s = 2 s 一个周期； 舵机：TIM3 配 PSC=71、ARR=19999 → 50 Hz（20 ms），angle 每 20 ms 变 1°，0→180 后反向，180→0 循环，CCR = 500+angle × 2000 / 180 
现象；呼吸灯 2 秒由暗到亮再转暗循环；舵机约 3.6 秒从 0° 匀速转到 180°，再转回 0° 

2-3 ADC 采集电位器电压 
位置；2-3/Core/Src/main.c 的 USER CODE BEGIN PV与 while(1) 内
操作；ADC1 单通道 IN0、12 位、采样时间 55.5 cycles、软件触发单次模式；每次采样依次调用 HAL_ADC_Start → HAL_ADC_PollForConversion(10 ms) → HAL_ADC_GetValue → HAL_ADC_Stop， 再换算 voltage = adc_val × 3.3f / 4095 
现象；转动旋钮 adc_val 在 04095 变化、voltage 在 03.3 V 变化，两端分别接近 0 和 4095
