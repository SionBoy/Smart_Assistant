<div align="center">

# Smart_Assistant · 智能桌面助手

**时钟与日历　｜　环境与健康监测　｜　天气同步　｜　音乐播放**

![STM32F429IGT6](https://img.shields.io/badge/STM32F429IGT6-180_MHz-1565C0?style=flat-square)
![FreeRTOS](https://img.shields.io/badge/FreeRTOS-10.5.1-00897B?style=flat-square)
![LVGL](https://img.shields.io/badge/LVGL-8.3.11-7952B3?style=flat-square)
![Display](https://img.shields.io/badge/RGB565-800%C3%97480-D97706?style=flat-square)
![Keil](https://img.shields.io/badge/Keil-MDK_5-346782?style=flat-square)

[功能与硬件](#hardware) · [编译与烧录](#build) · [SD 卡资源](#sd) · [联网配置](#wifi) · [上板验证](#test) · [任务与数据流](#tasks) · [目录导航](#files)

</div>

这款桌面助手以 STM32F429IGT6 为主控，用 FreeRTOS 调度各项任务，通过 LVGL 在 5 英寸触摸屏上显示时间、天气和传感器读数。轻触屏幕即可设置闹钟、查看环境数据或播放 SD 卡中的音乐。

> [!TIP]
> 首次上板建议保持 Wi-Fi 关闭，先验证显示、触摸和传感器，再配置天气与自动校时。

<a id="hardware"></a>

## 🖥️ 功能与硬件

| 功能 | 硬件与接口 | 使用方式 |
| --- | --- | --- |
| 显示与触摸 | 800 × 480 RGB 屏，LTDC、外部 SDRAM、Goodix GT911 / GT9157（I²C） | 触摸主界面图标打开各功能面板 |
| 时钟与闹钟 | RTC、蜂鸣器 | 查看日期和日历，通过时、分滚轮设置闹钟 |
| 环境监测 | DHT11、MQ-135（ADC）、火焰传感器 | 查看温湿度、空气质量读数和火焰检测状态 |
| 姿态与健康监测 | MPU6050（DMP）、MAX30102 | 在主界面按 KEY1 切换姿态角与心率、血氧显示 |
| 天气与校时 | ESP8266（串口 AT 指令） | 在设置面板打开 Wi-Fi，按需开启自动校时 |
| 音乐播放 | SD 卡（SDIO）、WM8978（I²C、I²S、DMA） | 打开音乐面板启动播放，可暂停、切歌或选择曲目 |

主控运行于 180 MHz。显示采用 RGB565，帧缓冲起始地址为 `0xD0000000`。移植到其他板卡时，先核对 [板级驱动](Drivers/BSP/) 中的引脚、屏幕时序和 SDRAM 配置。即使只验证部分功能，[启动代码](User/main.c) 也会初始化多种传感器。

<a id="build"></a>

## 🛠️ 编译与烧录

| 项目 | 仓库中的配置 |
| --- | --- |
| 开发环境 | Keil MDK-ARM 5，Arm Compiler 5.06 update 7（build 960） |
| 器件支持包 | Keil.STM32F4xx_DFP 2.15.0 |
| 目标器件 | STM32F429IGTx |
| 预处理宏 | `USE_HAL_DRIVER`、`STM32F429xx`、`USE_STM32F429I_DISCO` |
| 中间件 | [FreeRTOS 10.5.1](Middlewares/FreeRTOS/include/task.h)、[LVGL 8.3.11](Middlewares/LVGL/GUI/lvgl/lvgl.h)、[FatFs](Middlewares/FATFS/)、[Helix MP3](App/mp3/) |

1. 安装上述编译器和器件支持包，用 µVision 打开 [Smart_Assistant.uvprojx](Projects/MDK-ARM/Smart_Assistant.uvprojx)。
2. 如需更换曲目或联网，先按下文修改配置。把准备好的 SD 卡插入开发板。
3. 选择 **Project → Rebuild all target files**，检查本次构建的错误和警告。成功后确认 `Output/Smart_Assistant.hex` 已更新。
4. 在 **Options for Target → Debug** 中选择实际连接的调试器，下载固件并复位。
5. 打开 [USART1 调试串口](Drivers/BSP/usart/bsp_debug_usart.h)，使用 **115200、8N1**。开发板 PA9（TX）接串口适配器 RX，PA10（RX）接 TX，双方共地。

<a id="sd"></a>

## 💾 SD 卡资源

固件通过 [LVGL 的 FatFs 适配层](Middlewares/LVGL/GUI/lvgl/src/extra/libs/fsdrv/lv_fs_fatfs.c) 挂载逻辑盘 `0:`。在 SD 卡根目录建立以下目录，自备相应的图片和音频文件。

```text
SD 卡根目录
├── weather/
│   ├── 0.png
│   ├── 1.png
│   ├── …
│   └── 38.png
└── music/
    ├── 反方向的钟-周杰伦.mp3
    ├── 平凡之路.Live.-朴树.mp3
    ├── 十年-陈奕迅.mp3
    └── 英雄-doa.mp3
```

- **天气图标**按天气代码命名。界面启动时读取 `0:/weather/0.png`，联网后按返回值切换为 `0:/weather/<代码>.png`。代码 0 至 38 的含义见 [weather_all](User/Use_Sensor_Task.c#L52)。
- **播放列表**固定在固件中。使用自己的曲目时，同步修改 [music_task 中的文件路径](App/wm8978/mp3.c#L392) 和 [界面滚轮的曲目名称](Middlewares/LVGL/GUI_APP/generated/setup_scr_screen.c#L2060)，保持数量和顺序一致，再重新编译烧录。
- **中文文件名**依赖 [FatFs 配置](Middlewares/FATFS/source/ffconf.h)。当前启用长文件名，代码页为 936。若找不到歌曲，先核对文件名、标点和扩展名。

<a id="wifi"></a>

## 🌐 联网配置

上电时 [WIFI_PDN_INIT](User/main.c#L17) 将 PB13 拉低，默认关闭 ESP8266。联网参数目前直接写在 [esp8266.c](App/esp8266/esp8266.c) 中。

| 配置项 | 修改位置 | 说明 |
| --- | --- | --- |
| Wi-Fi | [AT+CWJAP](App/esp8266/esp8266.c#L33) | 替换热点名称和密码，保留 AT 指令的引号和转义格式 |
| 天气 | [GET_Weather](App/esp8266/esp8266.c#L125) | 使用自己的心知天气 API Key，按需将 `location=nanchang` 改为目标城市，默认单位为摄氏度 |
| 校时 | [GET_Time](App/esp8266/esp8266.c#L74) | 依赖第三方接口 `api.pinduoduo.com/api/server/_stm`，更换接口时同步调整时间戳解析逻辑 |

修改后重新编译烧录，在设置面板打开 Wi-Fi。当前任务按 RTC 小时判断更新时机，天气约每 3 小时更新一次，自动校时在小时变化时触发。打开开关后可能需要等待下一次检查条件满足。

> [!IMPORTANT]
> 请使用自己的联网凭据，提交代码前移除真实密码、API Key 和含有凭据的固件。

<a id="test"></a>

## ✅ 上板验证

以下为建议的检查顺序，需在实际硬件上验证。

| 步骤 | 操作与预期现象 | 异常时优先检查 |
| --- | --- | --- |
| 1. 启动 | 保持 Wi-Fi 关闭，确认主界面出现、时间递增、触摸响应 | 串口输出、外设初始化、SDRAM 和屏幕时序 |
| 2. 采集 | 查看温湿度，按 KEY1 切换两种监测模式 | 传感器接线、按键输入和采集返回值 |
| 3. 闹钟 | 设置下一分钟的闹钟，观察到点提示并尝试关闭 | RTC 时间、闹钟中断和蜂鸣器 |
| 4. 音乐 | 打开音乐面板，依次试播、暂停、切歌 | SD 卡挂载、曲目路径、WM8978 初始化日志 |
| 5. 联网 | 打开 Wi-Fi，查看连接日志，等待天气和校时更新 | 热点配置、接口响应、更新时间条件和 PNG 路径 |

<a id="tasks"></a>

## 🔄 任务与数据流

```mermaid
flowchart LR
    S["RTC 与传感器"] --> A["采集任务"] --> Q["数据队列"] --> G["LVGL 界面"]
    E["ESP8266"] <--> N["网络任务"]
    N -->|天气| G
    G -->|播放控制| M["音乐任务"]
    D["SD 卡"] --> M --> H["Helix 解码"] -->|I²S / DMA| W["WM8978"]
    classDef sensor fill:#D1FAE5,stroke:#059669,color:#064E3B
    classDef net fill:#DBEAFE,stroke:#2563EB,color:#1E3A8A
    classDef ui fill:#EDE9FE,stroke:#7C3AED,color:#4C1D95
    classDef audio fill:#FEF3C7,stroke:#D97706,color:#78350F
    class S,A,Q sensor
    class E,N net
    class G ui
    class D,M,H,W audio
```


[main.c](User/main.c) 完成硬件初始化后启动调度器。[AppTaskCreate](User/Use_Task.c#L51) 创建传感器队列和四个业务任务，挂起音乐任务后删除自身。

| 任务 | 优先级 | 栈深度（字） | 职责与调度 |
| --- | ---: | ---: | --- |
| `AppTaskCreate` | 1 | 256 | 仅在启动时运行 |
| `Sensor_Data_task` | 3 | 256 | 采集 RTC 和传感器数据，每轮结束延时 50 ms |
| `esp8266_task` | 3 | 512 | 检查联网开关、天气和校时条件，每轮结束延时 400 ms |
| `lv_gui_task` | 4 | 1100 | 初始化界面并运行 `lv_timer_handler()`，每轮结束延时 5 ms |
| `music_task` | 5 | 2048 | 打开音乐面板时恢复，初始化 WM8978 并运行播放列表 |

[FreeRTOSConfig.h](User/FreeRTOSConfig.h) 设置系统节拍为 1000 Hz。表中延时不包含采集、网络请求和界面处理耗时。

- **采集与显示**：[采集任务](User/Use_Sensor_Task.c#L8) 将 `SensorData_t` 写入长度为 20 的 `Senser_Queue`。[界面回调](Middlewares/LVGL/GUI_APP/generated/setup_scr_screen.c#L43) 每 100 ms 尝试读取一条。
- **网络与时间**：[网络任务](User/Use_Sensor_Task.c#L58) 读取界面开关，调用 ESP8266 驱动，更新天气控件或校准 RTC。
- **音频播放**：[界面事件](Middlewares/LVGL/GUI_APP/generated/events_init.c#L87) 控制播放任务。[播放器](App/wm8978/mp3Player.c) 读取 SD 卡文件，Helix 将 MP3 解码为 PCM，再通过 I²S 和 DMA 双缓冲送至 WM8978。

<a id="files"></a>

## 📂 目录导航

| 路径 | 内容 |
| --- | --- |
| [User/](User/) | 程序入口、任务创建、采集与联网逻辑、中断和 FreeRTOS 配置 |
| [App/](App/) | ESP8266、Helix MP3、WM8978 和播放控制 |
| [Drivers/](Drivers/) | BSP、CMSIS、STM32F4 HAL 和系统基础驱动 |
| [Middlewares/](Middlewares/) | FreeRTOS、FatFs 和 LVGL |
| [GUI_APP/](Middlewares/LVGL/GUI_APP/) | GUI Guider 生成的界面、事件与自定义代码 |
| [Projects/MDK-ARM/](Projects/MDK-ARM/) | Keil 工程和目标配置 |
| Output/ | 本地构建生成的固件、映射文件和日志，不随源码提交 |
