


# 🎙️📊 Real-Time Audio Level Analyzer (VU-Meter) & Loopback — STM32F407 Discovery (`MB997D`) + `INMP441` + `CS43L22`

**Author:** AVKROBOTICS  
**Location:** Kyiv, Ukraine (2026)  
**Platform:** STMicroelectronics **STM32F407G-DISC1 (`MB997D` / `STM32F407VGT6`)** @ 168 MHz, **FreeRTOS (CMSIS-RTOS v2)**, **INMP441** I2S MEMS Microphone, **CS43L22** Audio DAC, **ILI9341 (320×240)** / **ST7735 (128×160)** SPI TFT Display

---

## 📸 Hardware Prototype Preview

| STM32F407 Discovery (`MB997D`) + `INMP441` MEMS Mic + SPI TFT Display |
| :---: |
| ![STM32F407 Audio VU-Meter Prototype](docs/project_photo.png) |

---

## 📖 Project Overview

This real-time embedded DSP project implements a **live audio level analyzer (VU-meter) and digital audio loopback** on the **STM32F407 Discovery (`MB997D`)** board under **FreeRTOS (CMSIS-RTOS v2)**:

1. **Startup Diagnostic Melody & Display Check (`vDiagAudioTask` & `vDisplayTask`):** Initializes the TFT display and onboard **Cirrus Logic CS43L22** stereo DAC over `I2C1` (address `0x94`), playing a 7-note C-major scale (`MyMelody`: `C4`–`B4`, `500 ms` per note) over `I2S3 + DMA` while streaming live note indices and frequencies (`Hz`) to the screen via `displayQueueHandle`.
2. **Live `INMP441` MEMS Microphone Capture (`I2S2 + DMA`):** Captures real-time audio from an external **INMP441** omnidirectional I2S MEMS microphone (`48 kHz`), processes 256-sample blocks through an integer **1st-order Low-Pass Filter** (`Apply_LowPass_1stOrder`, α = 0.25) to suppress high-frequency thermal hiss, and duplicates the mono stream to stereo headphones via `CS43L22`.
3. **Differential 25 FPS TFT VU-Meter:** Computes peak signal amplitude (`peak_value / 85`, clamped to `0..100%`) every 6 audio DMA buffers and updates a green horizontal level bar (`BAND 100-1000 HZ`) at `25 FPS` (`40 ms` period via `osDelayUntil`) using differential rectangle rendering (`last_width` vs. `current_width`).

---

## 🛠️ Hardware Connections & Pinout (`MB997D` Board)

### 1. External Connections (`INMP441` Microphone & `ILI9341` / `ST7735` TFT Display)

| External Module | Module Pin | `STM32F407VGT6` (`MB997D`) Pin | Peripheral / Mode | Functional Description |
| :--- | :--- | :--- | :--- | :--- |
| **INMP441 MEMS Mic** | **VDD / GND** | **`3V3`** / **`GND`** | Power | 3.3 V supply & common ground |
| **INMP441 MEMS Mic** | **SCK (BCLK)** | **`PB10`** (`I2S2_CK`) | `I2S2` Master Clock (`AF5_SPI2`) | Serial bit clock (`48 kHz` frame rate) |
| **INMP441 MEMS Mic** | **WS (LRCK)** | **`PB12`** (`I2S2_WS`) | `I2S2` Word Select (`AF5_SPI2`) | Left/Right channel frame sync |
| **INMP441 MEMS Mic** | **SD (DATA)** | **`PC3`** (`I2S2_SD`) | `I2S2` Data In (`DMA1_Stream3`, Ch 0) | Digital audio data stream from microphone |
| **INMP441 MEMS Mic** | **L/R** | **`GND`** (or `3V3`) | Channel Select | `GND` = Left channel slot, `3V3` = Right channel slot |
| **TFT Display ( `ST7735` 128×160)** | **SCK (SCL)** | **`PE2`** *(or `PB3` `SPI1_SCK`)* | Software / Hardware `SPI1` | Display serial clock (`SOFT_SPI_SCK`, Pull-Up) |
| **TFT Display** | **MOSI (SDA)** | **`PE4`** *(or `PB5` `SPI1_MOSI`)* | Software / Hardware `SPI1` | Display serial data (`SOFT_SPI_MOSI`, Pull-Up) |
| **TFT Display** | **CS** | **`PD0`** (`ILI9341_CS`) | `GPIO_Output` (Pull-Up, Very High) | Display Chip Select (active-low) |
| **TFT Display** | **DC (A0)** | **`PD3`** (`ILI9341_DC`) | `GPIO_Output` (Pull-Up, Very High) | Data (`1`) / Command (`0`) register select |
| **TFT Display** | **RST** | **`PD1`** (`ILI9341_RST`) | `GPIO_Output` (Pull-Up, Very High) | Hardware display reset |
| **TFT Display** | **VCC / LED / GND** | **`3V3`** (or `5V`) / **`GND`** | Power | Backlight and controller power |

### 2. Onboard `MB997D` Peripherals (`CS43L22` Audio DAC & Status LEDs)

| Onboard Component | `STM32F407VGT6` Pin | Peripheral / Label | Functional Description |
| :--- | :--- | :--- | :--- |
| **CS43L22 Audio DAC** | `PA4`, `PC7`, `PC10`, `PC12` | `I2S3_WS`, `I2S3_MCK`, `I2S3_CK`, `I2S3_SD` (`AF6_SPI3`) | Headphone stereo DAC stream (`DMA1_Stream5`, Ch 0) |
| **CS43L22 Control** | `PB6` (SCL), `PB9` (SDA), `PD4` (RST) | `I2C1` (`AF4_I2C1`, Low Speed) + `GPIO_Output` | Codec register config (addr `0x94`, reg `0x06=0x04`) |
| **Status LEDs (`GPIOD`)** | `PD12`, `PD13`, `PD14`, `PD15` | `LED4` (Green), `LED3` (Orange), `LED5` (Red), `LED6` (Blue) | RTOS task states, DMA flags & stack overflow indicator |

---

## ⚙️ STM32CubeMX Configuration Summary (`Projekt18.ioc`)

* **System & Audio Clock Tree (`RCC` & `PLLI2S`):** `HSE = 8 MHz` → `PLL` (`PLLM=8, PLLN=336, PLLP=2`) → **`SYSCLK = 168 MHz`** (`AHB = 168 MHz`, `APB1 = 42 MHz`, `APB2 = 84 MHz`). Dedicated audio PLL (`PLLI2SN = 258, PLLI2SR = 3`) generates `86 MHz` `I2SClock` for `48 kHz` (`47.991 kHz`, `-0.01%` error) sampling.
* **Audio DMA (`DMA1`):**
  * `DMA1_Stream3` (`SPI2_RX`, Channel 0): Peripheral-to-Memory, Circular, Half-Word (16-bit), NVIC Priority `6`.
  * `DMA1_Stream5` (`SPI3_TX`, Channel 0): Memory-to-Peripheral, Circular, Half-Word (16-bit), NVIC Priority `6`.
* **RTOS & Timebase:** `CMSIS-RTOS v2` (`FreeRTOS`), HAL Timebase assigned to **`TIM5`** (Priority `0`), `NVIC_PRIORITYGROUP_4`.

---


## 📊 System Architecture & Real-Time Data Flow

```mermaid
flowchart LR
    MIC["INMP441 MEMS Mic<br/>(PB10 SCK, PB12 WS, PC3 SD)"]
    DMA_RX["DMA1_Stream3 (Circular)<br/>PdmRxBuffer[512]"]
    TASK_AUD["vDiagAudioTask (osPriorityHigh)<br/>1st-Order Low-Pass DSP Filter<br/>+ Peak VU Calculation"]
    DMA_TX["DMA1_Stream5 (Circular)<br/>PcmTxBuffer[1024]"]
    DAC["CS43L22 Audio DAC<br/>(I2S3 + I2C1 0x94)"]
    HP["Headphones Out"]
    QUEUE[["displayQueueHandle<br/>(16 x DisplayMsg_t)"]]
    TASK_DISP["vDisplayTask (osPriorityBelowNormal)<br/>25 FPS Differential Bar Render"]
    TFT["ILI9341 / ST7735 TFT<br/>(PE2 SCK, PE4 MOSI, PD0/1/3)"]
    NET["Stage 2 Reserved: vNetTask<br/>(AboveNormal, 4 KB Stack)<br/>LwIP UDP / LAN8720 Fiber"]
    LEDS["Onboard GPIOD Status LEDs<br/>PD12 Green | PD13 Orange<br/>PD14 Red | PD15 Blue"]

    MIC --> DMA_RX -- "IRQ Prio 6" --> TASK_AUD
    TASK_AUD --> DMA_TX --> DAC --> HP
    TASK_AUD -- "Every 6 buffers" --> QUEUE --> TASK_DISP --> TFT
    TASK_AUD -. "audioNetQueueHandle" .-> NET
    TASK_AUD -. "Task & DMA Diagnostics" .-> LEDS
```



## 📂 Project File Structure & Code Analysis

```text
STM32F407-INMP441-CS43L22-VU-Meter/
├── docs/
│   └── project_photo.png           # Assembled STM32F407 Discovery + INMP441 + TFT prototype
├── Core/
│   ├── Inc/
│   │   ├── main.h                  # Pin labels (ILI9341_CS/DC/RST, LED3..6) & HAL headers
│   │   ├── audio_loopback.h        # Monolith audio task registration & DMA flag definitions
│   │   ├── display_task.h          # DisplayMsg_t queue message struct & task API
│   │   ├── ili9341.h               # 320x240 TFT display driver API
│   │   ├── fonts.h                 # Font_8x12 & Font_5x8 bitmap font definitions
│   │   ├── melody.h                # Startup diagnostic melody definitions (MyMelody)
│   │   ├── my_pdm_filter.h         # Alternative PDM-to-PCM Hamming decimation & HPF/LPF API
│   │   ├── net_task.h              # Reserved optical fiber UDP streaming task API (vNetTask)
│   │   └── task_0.h / task0zv.h    # Standalone pre-RTOS display & 100 Hz audio test headers
│   └── Src/
│       ├── main.c                  # 168 MHz clock setup, PLLI2S, peripheral & RTOS init
│       ├── audio_loopback.c        # CS43L22 init, 7-note melody, I2S2/3 DMA & Low-Pass DSP
│       ├── display_task.c          # 25 FPS differential VU-meter & note telemetry renderer
│       ├── ili9341.c               # Atomic GPIOE->BSRR bit-banged SPI TFT graphics engine
│       ├── stm32f4xx_it.c          # DMA1_Stream3 HT/TC flag dispatcher & TIM5 IRQ handler
│       ├── stm32f4xx_hal_timebase_tim.c # 1 ms HAL tick timer source on TIM5
│       ├── i2s.c / i2c.c / dma.c   # Low-level MSP hardware & DMA1 Stream 3/5 initialization
│       ├── my_pdm_filter.c         # Hamming weight decimation + AntiRumble HPF & 2-stage LPF
│       ├── net_task.c              # Reserved vNetTask (4 KB stack) for LwIP/LAN8720 fiber link
│       ├── task_0.c / task0zv.c    # Isolated polling diagnostics (display & 100 Hz tone)
│       ├── fonts.c                 # ASCII 8x12 and 5x8 font lookup tables
│       ├── melody.c                # 7-note C-major scale (C4..B4) frequency/duration array
│       └── freertos.c              # vApplicationStackOverflowHook (Red LED PD14 fault trap)
├── Projekt18.ioc                   # STM32CubeMX hardware & clock configuration file
└── README.md                       # Project documentation
```

### Key Architectural Components
* **Interrupt-Driven DMA Flag Pipeline (`stm32f4xx_it.c` → `audio_loopback.c`):** `DMA1_Stream3_IRQHandler` captures Half-Transfer (`0x01`) and Transfer-Complete (`0x02`) flags from `I2S2_RX` (`INMP441`) and wakes `vDiagAudioTask` via `osThreadFlagsSet()`, processing 256 samples per half-buffer with zero polling overhead.
* **Optical Fiber Streaming Readiness (`net_task.c`):** Includes a pre-architected `vNetTask` (`osPriorityAboveNormal`, `4 KB` stack) waiting on `audioNetQueueHandle` to forward 256-sample mono PCM packets over `LwIP` UDP (`LAN8720` optical transceiver) in Stage 2.
* **Pre-RTOS Hardware Isolation Modules (`task_0.c` & `task0zv.c`):** Provides standalone polling-mode routines (`Run_Display_Only_Diagnostic_Test()` and `Run_Audio_Only_Diagnostic_Test()`) to validate the TFT display and `CS43L22` DAC independently of the RTOS scheduler.

---

## ⚠️ Known Limitations & Engineering Root-Cause Analysis

### Periodic Clicking in Headphones
Full-project inspection across `main.c`, `i2s.c`, `ili9341.c`, and `stm32f4xx_it.c` reveals four specific root causes behind the periodic clicks:
1. **FreeRTOS Tick Double-Increment & Priority Violation in `TIM5_IRQHandler` (`stm32f4xx_it.c`):** `TIM5_IRQHandler` manually invokes `xTaskIncrementTick()` and `portYIELD()` while running at NVIC Priority `0` (numerically above `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5`), alongside the native `SysTick_Handler`. Removing the manual FreeRTOS tick block from `TIM5_IRQHandler` prevents unsafe context switches during audio DMA transfers.
2. **I2S Framing Standard Mismatch (`main.c` vs. `i2s.c`):** `MX_I2S2_Init()` and `MX_I2S3_Init()` in `main.c` configure `I2S_STANDARD_PCM_SHORT` (matching `CS43L22` register `0x06 = 0x04`), whereas `i2s.c` specifies `I2S_STANDARD_PHILIPS`. Because the **INMP441** MEMS microphone strictly outputs **24-bit Standard I2S Philips** data inside a 32-bit slot (MSB delayed by 1 BCLK after WS), using `16-bit PCM Short` causes periodic bit-alignment slips.
3. **Global IRQ Masking in Software SPI (`ili9341.c`):** `ILI9341_Software_SPI_Send()` wraps every bit-banged byte in `__disable_irq()` / `__enable_irq()`, introducing micro-jitter to `DMA1_Stream3` / `DMA1_Stream5` servicing during VU-meter bar updates; migrating display transfers to hardware `SPI1` (`PB3`/`PB5`) with DMA eliminates this jitter completely.
4. **Duplicate Task Registration (`main.c`):** `AudioTask_Register()` and `DisplayTask_Register()` are called both before `osKernelInitialize()` in `main()` and again inside `StartDefaultTask()`.

---

## 📜 License & Credits

Developed by **AVKROBOTICS** — Kyiv, Ukraine, 2026.

