# 🎙️📊 Real-Time Audio Level Analyzer (VU-Meter) & Loopback V1_2 — STM32F407 Discovery (`MB997D`) + `INMP441` + `CS43L22`

**Version:** `V1_2` (Click-Free 24-Bit `I2S Philips` Audio Engine & Digital Preamp Release)  
**Author:** AVKROBOTICS  
**Location:** Kyiv, Ukraine (2026)  
**Platform:** STMicroelectronics **STM32F407G-DISC1 (`MB997D` / `STM32F407VGT6`)** @ 168 MHz, **FreeRTOS (CMSIS-RTOS v2)**, **INMP441** I2S MEMS Microphone, **CS43L22** Audio DAC, **ST7735 (128×160)** SPI TFT Display

---

## 📸 Hardware Prototype Preview

| STM32F407 Discovery (`MB997D`) + `INMP441` MEMS Mic + SPI TFT Display |
| :---: |
| ![STM32F407 Audio VU-Meter Prototype](docs/project_photo.png) |

---

## 📖 Project Overview (`V1_2`)

**V1_2** delivers a click-free, real-time embedded DSP **audio level analyzer (VU-meter) and digital audio loopback** on the **STM32F407 Discovery (`MB997D`)** board under **FreeRTOS (CMSIS-RTOS v2)**:

1. **Startup Diagnostic Melody & Display Check (`vDiagAudioTask` & `vDisplayTask`):** Initializes the TFT display and onboard **Cirrus Logic CS43L22** stereo DAC over `I2C1` (address `0x94`, `I2S Philips 16-bit` mode), playing a 7-note C-major scale (`MyMelody`: `C4`–`B4`, `500 ms` per note) over `I2S3 + DMA` while streaming live note indices and frequencies (`Hz`) to the screen via `displayQueueHandle`.
2. **Click-Free 24-Bit `INMP441` MEMS Microphone Capture (`I2S2 + DMA`):** Captures real-time audio from an external **INMP441** omnidirectional I2S MEMS microphone (`48 kHz`, `24 Bits Data on 32 Bits Frame`), extracts the upper 16 bits of the active channel (`PdmRxBuffer[i * 4]`), applies a **1st-order Low-Pass Filter** (`Apply_LowPass_1stOrder`, α = 0.25) plus a **12× digital preamp with `±30000` saturation limiter**, and outputs clean stereo audio to headphones via `CS43L22`.
3. **Differential 25 FPS TFT VU-Meter:** Computes peak signal amplitude (`peak_value / 85`, clamped to `0..100%`) every 8 audio DMA buffers and updates a green horizontal level bar (`BAND 100-1000 HZ`) at `25 FPS` (`40 ms` period via `osDelayUntil`) using differential rectangle rendering (`last_width` vs. `current_width`).

---

## 🛠️ Hardware Connections & Pinout (`MB997D` Board)

### 1. External Connections (`INMP441` Microphone & `ILI9341` / `ST7735` TFT Display)

| External Module | Module Pin | `STM32F407VGT6` (`MB997D`) Pin | Peripheral / Mode | Functional Description |
| :--- | :--- | :--- | :--- | :--- |
| **INMP441 MEMS Mic** | **VDD / GND** | **`3V3`** / **`GND`** | Power | 3.3 V supply & common ground |
| **INMP441 MEMS Mic** | **SCK (BCLK)** | **`PB10`** (`I2S2_CK`) | `I2S2` Master Clock (`AF5_SPI2`) | Serial bit clock (`48 kHz` frame rate, 64 BCLK/frame) |
| **INMP441 MEMS Mic** | **WS (LRCK)** | **`PB12`** (`I2S2_WS`) | `I2S2` Word Select (`AF5_SPI2`) | Left/Right channel frame sync |
| **INMP441 MEMS Mic** | **SD (DATA)** | **`PC3`** (`I2S2_SD`) | `I2S2` Data In (`DMA1_Stream3`, Ch 0) | 24-bit I2S Philips audio stream from microphone |
| **INMP441 MEMS Mic** | **L/R** | **`GND`** *(or `3V3`)* | Channel Select | `GND` = Left slot (`[i * 4]`), `3V3` = Right slot (`[i * 4 + 2]`) |
| **TFT Display (`ST7735` 128×160)** | **SCK (SCL)** | **`PE2`** *(or `PB3` `SPI1_SCK`)* | Software / Hardware `SPI1` | Display serial clock (`SOFT_SPI_SCK`, Pull-Up) |
| **TFT Display** | **MOSI (SDA)** | **`PE4`** *(or `PB5` `SPI1_MOSI`)* | Software / Hardware `SPI1` | Display serial data (`SOFT_SPI_MOSI`, Pull-Up) |
| **TFT Display** | **CS** | **`PD0`** (`ILI9341_CS`) | `GPIO_Output` (Pull-Up, Very High) | Display Chip Select (active-low) |
| **TFT Display** | **DC (A0)** | **`PD3`** (`ILI9341_DC`) | `GPIO_Output` (Pull-Up, Very High) | Data (`1`) / Command (`0`) register select |
| **TFT Display** | **RST** | **`PD1`** (`ILI9341_RST`) | `GPIO_Output` (Pull-Up, Very High) | Hardware display reset |
| **TFT Display** | **VCC / LED / GND** | **`3V3`** (or `5V`) / **`GND`** | Power | Backlight and controller power |

### 2. Onboard `MB997D` Peripherals (`CS43L22` Audio DAC & Status LEDs)

| Onboard Component | `STM32F407VGT6` Pin | Peripheral / Label | Functional Description |
| :--- | :--- | :--- | :--- |
| **CS43L22 Audio DAC** | `PA4`, `PC7`, `PC10`, `PC12` | `I2S3_WS`, `I2S3_MCK`, `I2S3_CK`, `I2S3_SD` (`AF6_SPI3`) | Headphone stereo DAC stream (`DMA1_Stream5`, Ch 0) |
| **CS43L22 Control** | `PB6` (SCL), `PB9` (SDA), `PD4` (RST) | `I2C1` (`AF4_I2C1`, Low Speed) + `GPIO_Output` | Codec register config (addr `0x94`, reg `0x06 = 0x07` I2S Philips) |
| **Status LEDs (`GPIOD`)** | `PD12`, `PD13`, `PD14`, `PD15` | `LED4` (Green), `LED3` (Orange), `LED5` (Red), `LED6` (Blue) | RTOS task states, DMA flags & stack overflow indicator |

---

## ⚙️ STM32CubeMX Configuration Summary (`V1_2` — `Projekt18.ioc`)

* **Clock Tree (`RCC` & `PLLI2S`):**
  * `HSE = 8 MHz` → `PLL` (`PLLM = 8`, `PLLN = 336`, `PLLP = 2`) → **`SYSCLK = 168 MHz`** (`AHB = 168 MHz`, `APB1 = 42 MHz`, `APB2 = 84 MHz`).
  * Dedicated audio PLL (`PLLI2SN = 258`, `PLLI2SR = 3`) generates `86 MHz` `I2SClock` for accurate **`48 kHz`** (`47.991 kHz`, `-0.01%` error) audio sampling.
* **Multimedia → `I2S2` (INMP441 Microphone RX):**
  * **Mode:** `Mode Master Receive` (`I2S_MODE_MASTER_RX`), `FullDuplexMode = DISABLE`.
  * **Communication Standard:** **`I2S Philips`** (`I2S_STANDARD_PHILIPS`).
  * **Data and Frame Format:** **`24 Bits Data on 32 Bits Frame`** (`I2S_DATAFORMAT_24B`).
  * **Audio Frequency:** `48 KHz`, `CPOL = Low`.
* **Multimedia → `I2S3` (CS43L22 Headphone DAC TX):**
  * **Mode:** `Mode Master Transmit` (`I2S_MODE_MASTER_TX`), `Master Clock Output = Activated` (`PC7`).
  * **Communication Standard:** **`I2S Philips`** (`I2S_STANDARD_PHILIPS`).
  * **Data and Frame Format:** **`16 Bits Data on 16 Bits Frame`** (`I2S_DATAFORMAT_16B`).
* **DMA & NVIC (`FreeRTOS` Safe):**
  * `DMA1_Stream3` (`SPI2_RX`, Channel 0): Peripheral-to-Memory, Circular, Half-Word (16-bit), DMA Priority **`High`**, NVIC Priority **`6`**.
  * `DMA1_Stream5` (`SPI3_TX`, Channel 0): Memory-to-Peripheral, Circular, Half-Word (16-bit), DMA Priority **`Medium`**, NVIC Priority **`6`**.
  * HAL Timebase: **`TIM5`** (NVIC Priority `0`), `NVIC_PRIORITYGROUP_4`, single-instance FreeRTOS task creation inside `StartDefaultTask()`.

---

## 📊 System Architecture & Real-Time Data Flow

```mermaid
flowchart LR
    MIC["INMP441 MEMS Mic<br/>24-bit I2S Philips (48 kHz)<br/>(PB10 SCK, PB12 WS, PC3 SD)"]
    DMA_RX["DMA1_Stream3 (Circular, High)<br/>PdmRxBuffer[1024] (512 x 24B words)"]
    TASK_AUD["vDiagAudioTask (osPriorityHigh)<br/>Channel Extract [i*4] + Low-Pass DSP<br/>+ 12x Digital Preamp & Limiter"]
    DMA_TX["DMA1_Stream5 (Circular, Med)<br/>PcmTxBuffer[512] (16-bit Stereo)"]
    DAC["CS43L22 Audio DAC<br/>(I2S3 Philips + I2C1 0x94)"]
    HP["Clean Headphones Out"]
    QUEUE[["displayQueueHandle<br/>(16 x DisplayMsg_t)"]]
    TASK_DISP["vDisplayTask (osPriorityBelowNormal)<br/>25 FPS Differential Bar Render"]
    TFT[" ST7735 TFT<br/>(PE2 SCK, PE4 MOSI, PD0/1/3)"]
    NET["Stage 2 Reserved: vNetTask<br/>(AboveNormal, 4 KB Stack)<br/>LwIP UDP / LAN8720 Fiber"]

    MIC --> DMA_RX -- "IRQ Prio 6" --> TASK_AUD
    TASK_AUD --> DMA_TX --> DAC --> HP
    TASK_AUD -- "Every 8 buffers" --> QUEUE --> TASK_DISP --> TFT
    TASK_AUD -. "audioNetQueueHandle" .-> NET
```

---

## ✅ `V1_2` Audio & DSP Engineering Upgrades

* **Native 24-Bit `I2S Philips` Alignment:** Reconfigured `I2S2` to `I2S_STANDARD_PHILIPS` + `I2S_DATAFORMAT_24B` and `CS43L22` (`reg 0x06 = 0x07`) to `I2S Philips`, matching the `INMP441` hardware protocol and eliminating frame-slip clicks.
* **Exact HAL 24-Bit DMA Buffer Sizing:** Matched `PDM_DMA_SAMPLES = 512` (32-bit words) with `uint16_t PdmRxBuffer[1024]` (`128` mono samples per half-buffer), preventing buffer overruns into adjacent RAM.
* **12× Digital Preamp with Saturation Limiter:** Amplifies the 16-bit MSB slice of the 24-bit MEMS stream (`filtered * 12`) with soft clamping at `±30000` for clear, distortion-free speech monitoring.
* **Clean RTOS Tick & Task Lifecycle:** Removed duplicate pre-kernel task registrations in `main.c` and manual tick increments in `TIM5_IRQHandler` (`stm32f4xx_it.c`).

---

## 📜 License & Credits

Developed by **AVKROBOTICS** — Kyiv, Ukraine, 2026.

