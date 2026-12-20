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

电控第三次作业

3-1.1 串口发目标角度控制舵机并回显
位置；3-1.1/Core/Src/main.c 的 main函数前、while(1)内
操作；USART1 配 115200、8 数据位、无校验、1 停止位并开全局中断，USER CODE 2 里用 HAL_UART_Receive_IT 启动单字节接收，同时 HAL_TIM_PWM_Start 启动 TIM3_CH1；TIM3 配 PSC=71、ARR=19999 → 50Hz（周期 20ms）;l回调里把字节交给 Parse_Byte 三态状态机：等 0xA5 → 收角度 → 收 CRC，凑满 3 字节用 CRC08_Verify(frame,3) 校验，通过则取 frame[1] 作角度并置 new_cmd=1，任一状态收到非预期字节都退回等帧头；主循环见 new_cmd 后把角度限幅到 180，按 CCR = 500 + 角度×2000/180 写入 TIM3_CH1，再用 sprintf 拼 "ANGLE xx\r\n" 从 USART1 回发，最后清 new_cmd
现象；HEX 发 A5 00 90 → 舵机到 0° 并回 "ANGLE 0"；发 A5 5A 35 → 90°、回 "ANGLE 90"；发 A5 B4 C3 → 180°、回 "ANGLE 180"

3-1.2 USB 虚拟串口发目标角度控制舵机并回显
位置；3-1.2/Core/Src/main.c 的 main函数前、while(1)内；接收接在 USB_DEVICE/App/usbd_cdc_if.c 的 CDC_Receive_FS
操作；CubeMX 里开 USB Device(FS)、类选 CDC（虚拟串口），时钟保证 SYSCLK 72MHz、USB 48MHz（PLL ÷1.5），生成后得到 MX_USB_DEVICE_Init() 与 USB_DEVICE 目录;TIM3 配 PSC=71、ARR=19999 → 50Hz，用 HAL_TIM_PWM_Start 启动；USB 收到数据时 CDC_Receive_FS 逐字节调用同一个 Parse_Byte，经 CRC08_Verify(frame,3) 校验通过后置 new_cmd=1；主循环按 CCR = 500 + 角度×2000/180 设比较值，再用 sprintf 拼 "ANGLE xx\r\n" 交给 CDC_Transmit_FS 回发，返回 USBD_BUSY 时原地重试，回发后清 new_cmd
现象；设备管理器出现 "USB 串行设备 (COMx)"（不是 CH340 的 COM 口），串口助手选该口后 HEX 发 A5 5A 35 → 舵机 90°、回 "ANGLE 90"；
发 A5 00 90 / A5 B4 C3 分别到 0° / 180°

3-2 串口收两行字符串，求最长公共连续子串
位置；3-2/Core/Src/main.c 的 main函数前、while(1)内
操作；USART1 配 115200、8 数据位、无校验、1 停止位并开全局中断，USER CODE 2 里用 HAL_UART_Receive_IT 启动单字节中断接收；回调里把字节交给 Parse_Byte：遇 '\r' 直接丢弃，遇 '\n' 结束当前行并 lineIndex++，收到 2 行置 ready=1；普通字符在长度 <32 时存入 line[lineIndex]，每行最多 32 个字母；主循环见 ready 后调用 Solve：用 static dp[33][33] 求最长公共连续子串，两字符相等则 dp=左上+1，不等则 dp=0，边算边记 bestlen 与该子串在第一行的起点 beststart，长度并列时取起点更小的；结果按“子串\r\n”回复，无公共则回“NONE\r\n”；回复后清 linelen[0]、linelen[1] 与 ready，等待下一组输入
现象；发 BLUEBOAT / REDBOAT 各一次回车 → 回 BOAT；发 ABC / XYZ → 回 NONE；发 ABXXCD / CDYYAB → 回 AB

电控组第四次作业

4-1 LM75A 温度采集并串口显示
位置；4-1/Core/Src/main.c 的 main函数前、while(1)内
操作；I2C1配PB6=SCL、PB7=SDA，USART1配PA9/PA10、115200 8N1，TIM2配PSC=71、ARR=999 → 1ms 中断，回调里tick++，满500ms置read_flag;主循环read_flag后调用LM75A_ReadTemp()：先发地址和指针寄存器0x00再用HAL_I2C_Master_Receive 读2字节，拼成int16 右移5位取11位补码，乘0.125得温度；用sprintf 拼 "temp:%.3f C\r\n"，HAL_UART_Transmit从USART1发出
现象；串口每 0.5 秒打印一行温度，手捏传感器数值上升、松手回落

4-2 W25Q64 写入、断电保存、上电读回
位置；4-2/Core/Src/main.c 的 main函数前、while(1)内
操作；SPI1 配 Full-Duplex Master、8位、MSB、Prescaler=64（1.125MHz）、CPOL=Low、CPHA=1Edge，PA4=W25Q_CS、PA5=SCK、PA6=MISO、PA7=MOSI；USART1 115200；命令以回车结束：w<数字> 先发 0x06 写使能，再发0x20+00 00 00 擦除地 0扇区、0x02+地址+数据 页编程，r发0x03+地址,读16字节并回显；读写用HAL_SPI_Transmit/HAL_SPI_Receive，等擦写完成用读状态0x05轮询BUSY位
现象；发 w123回OK,再发r回12345;断电后重新上电发r仍回123

4-3a CAN 发送板
位置；4-3a/Core/Src/main.c 的 main函数前、while(1)内
操作；CAN 配 Prescaler=4、BS1=4TQ、BS2=4TQ、SJW=1TQ → 1Mbit/s，PA11=CAN_RX、PA12=CAN_TX，PA1 按键上拉输入；20ms 消抖确认按下后把 mode 在 0/1 之间翻转，用 CAN_Send 发标准帧 ID=0x123、DLC=1、data[0]=mode
现象；每按一次按钮，CAN总线上发出一帧

4-3b CAN 接收板
位置；4-3b/Core/Src/main.c 的 main函数前、while(1)内
操作:CAN位时序与发送板相同；过滤器用 IDMASK、32位、FilterIdHigh=0x123<<5、FilterMaskIdHigh=0x7FF<<5、FIFO0、ENABLE；主循环轮询FIFO0，收到 ID=0x123 的帧后取data[0]赋给mode；mode=0 时 LED 常亮，mode=1 时每250ms翻转一次（2Hz 闪烁）
现象；上电LED常亮；按发送板按钮后LED变2Hz闪烁，再按一次恢复常亮