# STM32F103 手写外设驱动库

> 吕增雄 · 仲恺农业工程学院 机械电子工程 · STM32 自学作品集
> 全部驱动手写（HAL 库 + 寄存器位级理解），非 CubeMX 一键生成。

## 仓库说明

这个仓库收录我在 STM32F103C8T6 上手写的外设驱动与练习工程。每个模块都经过「闭卷重写 → 卡壳查证 → 烧录验证」的刻意练习流程，源代码注释中保留了复习标记与踩坑记录。

**技术栈**：STM32F103C8T6 · HAL 库 · Keil MDK 5 · Cortex-M3 / 72MHz

## 项目清单

| 项目 | 核心内容 | 关键技术点 |
|---|---|---|
| `01-three-channel-adc` | 三路 ADC 采集（电位器/光敏/热敏） | 连续转换 + 循环 DMA、ADC 专属时钟 12MHz、电压换算、枚举替代魔数 |
| `02-potentiometer-led` | 电位器控制 LED | ADC 单通道、PWM 输出、非阻塞定时 |

## 01-three-channel-adc 技术细节

- **三路 ADC + DMA**：ADC1 使用 DMA1_Channel1，连续转换 + 循环模式，后台自动更新 raw 缓冲区
- **模拟量换算**：`V = raw / 4095 × 3.3`（前提：模块 VDD 与 ADC 参考电压都为 3.3V）
  - 电位器：`V / 3.3 × 100%`
  - 光敏：定性判断（V 低 = 光强）
  - 热敏：电压 → 电阻 → 温度（三步，`RT1 = 10K × V / (3.3 − V)`）
- **ADC 专属时钟配置**：F103 的 ADC 上限 14MHz，默认 PCLK2/2 = 36MHz 属超频；用 `HAL_RCCEx_PeriphCLKConfig` 配 PCLK2/6 = 12MHz
- **串口不定长接收**：USART1_RX = DMA1_Channel5，IDLE 中断判帧结束，`rx_len = LENGTH − __HAL_DMA_GET_COUNTER()`
- **踩坑记录**：
  - DO 引脚是数字输出，MCU 侧必须配 `GPIO_MODE_INPUT`，配 ANALOG 会断开数字输入导致读出恒 0
  - 后初始化的外设若写错同一 DMA 通道，会劫持先初始化的那个
  - 非阻塞定时判断用 `>=`，用 `==` 卡精确差值会永远错过

## 目录结构

```
stm32-bsp/
├── 01-three-channel-adc/
│   ├── User/        # 手写驱动：adc.c/.h、uart.c/.h、main.c、中断等
│   ├── Project/     # Keil 工程文件（.uvprojx / .uvoptx）
│   ├── Libraries/   # ST 官方 HAL 库（用于编译，非本人作品）
│   └── Doc/         # 练习目标与踩坑记录
└── 02-potentiometer-led/
    └── ...
```

> 注：`.bak_` 复习备份文件、编译产物（Objects/Listings）已通过 `.gitignore` 过滤，不进入仓库。

## 编译与烧录

1. Keil MDK 5 打开 `Project/*.uvprojx`
2. 编译（F7）→ 烧录（F8），下载器 ST-Link / J-Link 均可
3. 串口助手波特率 115200 查看输出

## 学习路线

本人正按「裸机 → RTOS → 通信协议 → 完整项目」路线推进，当前阶段：补齐 C 语言底层原理（函数指针 / volatile / 内存模型）→ FreeRTOS 实操 → RS485/Modbus 采集终端项目。
