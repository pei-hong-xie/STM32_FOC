# STM32_FOC

基于 **STM32G431** 的永磁同步电机 / BLDC FOC 控制工程。  
工程由 **CubeMX/HAL 外设初始化代码** 与 **自研控制模块** 组成，控制主链路围绕：

- `TIM1` 中心对齐 PWM
- `ADC1 / ADC2` 注入采样
- `TLE5012B` 角度反馈
- `Current_Loop + Speed_Loop` 双闭环控制
- `CDCTL + TuneControl + WaveTrace` 在线调参与波形观测

当前工程默认按“**上电初始化 -> 标定 -> 自动进入速度环**”方式运行。

---

## 1. 工程概览

### 1.1 主要功能

- 三相 PWM 输出与 SVPWM 调制
- 两电阻相电流采样与三相电流重构
- 基于编码器反馈的电角度计算
- `d / q` 轴双 PI 电流环
- 速度外环 + 电流内环双闭环控制
- 母线电压补偿、死区补偿、采样组合动态切换
- 启动阶段 ADC 零点校准、角度校准、相序识别
- 在线调参、波形上传、串口日志输出

### 1.2 平台与外设

- MCU：`STM32G431xx`
- 驱动芯片：`DRV8323RS`
- 角度传感器：`TLE5012B`
- 调试串口：`USART3`
- 通信链路：`SPI2 + CDCTL`

---

## 2. 目录结构

```text
STM32_FOC/
├─ Core/                  CubeMX 生成的主程序、外设初始化、中断框架
├─ Drivers/               STM32 HAL / CMSIS
├─ componen/              控制与功能模块
│  ├─ FOC/                FOC 数学、Current_Loop、Speed_Loop
│  ├─ Current_Sensor/     电流采样、重构、母线电压、电角度更新
│  ├─ TLE5012B/           编码器读角与速度估算
│  ├─ PWM/                PWM 启停与占空比更新
│  ├─ DRV8323RS/          驱动器配置与故障检测
│  ├─ PID/                通用 PID / PI 控制器
│  ├─ CDCTL/              底层通信接口
│  ├─ TuneControl/        在线调参
│  ├─ WaveTrace/          波形采集与上传
│  ├─ Debug/              串口日志
│  └─ cdnet/              通信协议栈
├─ MDK-ARM/               Keil 工程
├─ build/                 Make 构建输出目录
├─ tools/                 本地辅助脚本
├─ STM32_FOC.ioc          CubeMX 工程文件
└─ Makefile               GCC 构建入口
```

---

## 3. 软件运行主线

### 3.1 初始化顺序

应用入口在 [Core/Src/main.c](Core/Src/main.c)。

默认初始化顺序为：

1. `HAL_Init()` / `SystemClock_Config()`
2. `MX_GPIO_Init()` / `MX_DMA_Init()` / `MX_TIM1_Init()` / `MX_SPIx_Init()` / `MX_ADCx_Init()` / `MX_USART3_UART_Init()` / `MX_I2C1_Init()`
3. `DRV8323RS_Init()`
4. `Current_Sensor_Init()`
5. `TLE5012B_Init()`
6. `PWM_Start()`
7. `CurrentLoop_Init()`
8. 若 `APP_ENABLE_COMM = 1`，继续执行：
   - `CDCTL_Init()`
   - `TuneControl_Init()`
   - `WaveTrace_Init()`
9. 进入主循环

### 3.2 实时控制链路

控制主链路为：

```text
TIM1 -> ADC1/ADC2 注入采样 -> ADC1_2 中断 ->
Current_Sensor_AdcIsr() -> CurrentLoop_Step()
```

其中：

- `TIM1` 产生三相中心对齐 PWM，同时通过 `TRGO2` 触发 ADC 注入采样
- `ADC1 / ADC2` 采两路相电流，常规通道低频更新母线电压
- `Current_Sensor` 完成：
  - 采样读取
  - 三相电流重构
  - 电角度更新
  - `id / iq` 计算
- `CurrentLoop_Step()` 完成：
  - 速度环更新
  - `d / q` 轴 PI 调节
  - `InvPark + SVPWM`
  - 死区补偿
  - PWM 更新
  - WaveTrace 数据推送

---

## 4. 控制策略

### 4.1 电流环

电流环为 `d / q` 轴双 PI 结构，运行在 `ADC1_2_IRQn` 中断中，是实时性最高的部分。

当前初始化参数见 [componen/FOC/Current_Loop.c](componen/FOC/Current_Loop.c)：

- `d` 轴 PI：`kp = 0.07`，`ki = 50.0`
- `q` 轴 PI：`kp = 0.16`，`ki = 50.0`

同时结合了：

- 母线电压补偿
- 死区补偿
- ADC 采样组合动态切换

### 4.2 速度环

速度环为外环，输出 `iq_target` 作为电流环 `q` 轴给定。

当前默认参数见 [componen/FOC/Speed_Loop.h](componen/FOC/Speed_Loop.h)：

- `Kp = 0.12`
- `Ki = 2.0`
- `Kd = 0.0`
- `update_divider = 5`
- `accel_rpm_s = 1200`
- `iq_limit = 3000`

速度环软件同时维护：

- `target_rpm_cmd`：命令目标
- `target_rpm`：斜坡后的实际参考

因此目标速度不会一步跳变，而是按加速度限制逐步逼近。

---

## 5. 默认配置

默认控制相关宏定义位于 [componen/FOC/Current_Loop.h](componen/FOC/Current_Loop.h)。

当前默认值：

- `CURRENT_LOOP_AUTO_START = 1`
- `CURRENT_LOOP_DEFAULT_MODE = CURRENT_LOOP_MODE_SPEED`
- `CURRENT_LOOP_DEFAULT_DIR = FORWARD`
- `CURRENT_LOOP_DEFAULT_SPEED_TARGET_RPM = 1200.0f`
- `CURRENT_LOOP_DEFAULT_SPEED_ACCEL_RPM_S = 1200.0f`
- `CURRENT_LOOP_DEFAULT_SPEED_IQ_LIMIT = 3000.0f`

也就是说，当前固件默认：

- 上电后完成标定
- 自动进入速度环
- 默认目标机械转速为 `1200 rpm`

---

## 6. 标定逻辑

`CurrentLoop_Init()` 不只是初始化控制器，还包含启动标定流程：

- ADC 零点校准
- 转子角度校准
- 相序识别
- 电机接线交换判断

标定配置见 `CurrentLoop_CalibConfig`：

- `adc_samples = 200`
- `align_ms = 500`
- `angle_samples = 100`
- `voltage = 350.0f`

注意：

- 这里的 `voltage = 350.0f` 是**控制器内部用于角度标定的电压指令幅值**
- 不是物理意义上的 `350 V`

---

## 7. 通信、调参与波形

### 7.1 通信开关

位于 [Core/Inc/main.h](Core/Inc/main.h)：

- `APP_ENABLE_COMM = 1U`
- `APP_ENABLE_RUNTIME_LOG = 0U`

### 7.2 TuneControl

`TuneControl` 用于在线调参，当前主要支持速度环参数：

- `Kp / Ki / Kd`
- `target_rpm`
- `accel_rpm_s`
- `iq_limit`
- 模式切换

### 7.3 WaveTrace

`WaveTrace` 用于上传控制过程关键变量。当前可上传的主要通道包括：

- `ia / ib / ic`
- `id / iq`
- `va / vb / vc`
- `speed_target_rpm`
- `speed_meas_rpm`
- `speed_iq_ref`
- `angle_raw / angle_elec`

默认：

- `WAVETRACE_PORT = 2`
- `WAVETRACE_DEFAULT_DECIMATION = 64`

### 7.4 上位机

本固件配套上位机位于上级目录：

```text
F:\Hard_Ware_Project\FOC\Wave_Trace
```

它提供：

- Web 波形显示
- 在线调参
- PID 状态读取
- CSV 导出

---

## 8. 构建方式

### 8.1 GCC / Make

工程根目录已提供 `Makefile`，默认目标为：

- `STM32_FOC.elf`
- `STM32_FOC.hex`
- `STM32_FOC.bin`

使用方式：

```bash
make
```

若工具链不在环境变量中，可指定：

```bash
make GCC_PATH=/path/to/arm-none-eabi/bin
```

### 8.2 Keil

也可直接使用：

```text
MDK-ARM/
```

中的工程进行编译、下载与调试。

---

## 9. 当前实现说明

### 9.1 编码器读取

当前 `TLE5012B` 默认配置为：

- `TLE5012B_USE_DMA_SAMPLING = 0`

即当前版本默认使用**阻塞式 SPI 读角度**。  
DMA 读取方案代码已预留，但未默认启用。

### 9.2 上位机调参稳定性

当前 `WaveTrace` 与 `TuneControl` 共用 `CDCTL` 通信链路。  
在持续波形流开启时，`Read PID / Apply Parameters` 偶发超时的概率会增加。

更稳妥的使用方式是：

1. 先停止波形流
2. 再读取 / 修改 PID
3. 完成后重新启动波形

### 9.3 Debug 输出

`Debug` 模块目前为阻塞式串口发送，适合：

- 启动日志
- 标定结果
- 故障定位

不适合替代高速波形链路。

---

## 10. 适合快速了解工程的入口文件

如果你是第一次看这个工程，建议按这个顺序读：

1. [Core/Src/main.c](Core/Src/main.c)
2. [componen/Current_Sensor/Current_Sensor.c](componen/Current_Sensor/Current_Sensor.c)
3. [componen/FOC/Current_Loop.c](componen/FOC/Current_Loop.c)
4. [componen/FOC/Speed_Loop.c](componen/FOC/Speed_Loop.c)
5. [componen/WaveTrace/WaveTrace.c](componen/WaveTrace/WaveTrace.c)
6. [componen/TuneControl/TuneControl.c](componen/TuneControl/TuneControl.c)

---

## 11. 一句话总结

这是一个以 **STM32G431 + TIM1/ADC1/ADC2 + TLE5012B + DRV8323RS** 为硬件基础、以 **速度外环 + 电流内环 FOC** 为核心控制策略，并具备 **在线调参与波形观测能力** 的完整电机控制固件工程。

