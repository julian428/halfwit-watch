# Ultra-Low-Power Hybrid Smartwatch

![MCU](https://img.shields.io/badge/MCU-STM32U031K8U6-03234B?style=flat-square&logo=stmicroelectronics)
![Core](https://img.shields.io/badge/Core-ARM_Cortex--M0+-0091BD?style=flat-square&logo=arm)

> **The utility of a modern health & environmental tracker with year-long battery life and simplicity of a classic digital watch.**

---

## Overview & Project Vision

Modern wearables force an uncomfortable compromise:
* **Full-featured smartwatches** offer rich health tracking and sensors, but demand daily or weekly charging due to power-hungry OLED screens and high-frequency application processors.
* **Classic digital watches** run for years on a single coin-cell battery and remain effortlessly readable in direct sunlight, but offer zero health telemetry, environmental awareness, or silent haptic notifications.

This project is a custom-engineered hardware, mechanical, and embedded firmware watch designed from the ground up to bridge this gap. By combining STMicroelectronics' ultra-low-power **STM32U0** platform, a reflective **Memory-in-Pixel display**, and intelligent sensors that autonomously buffer data in internal hardware registers while the main processor sleeps, the watch delivers continuous 24/7 health and environmental tracking with a target autonomy of **~1 year on a single CR2032 coin-cell battery**.

### Core Capabilities
* **Always-On Sunlight-Readable Display:** 128×128 reflective Sharp Memory LCD that requires microamps to maintain a static image, paired with an on-demand PWM-dimmed LED light for nighttime visibility.
* **Silent Haptic Alarm & Timer:** Uses a dedicated Texas Instruments haptic driver (`DRV2605L`) and vibration motor to wake the wearer silently without disturbing others.
* **24/7 Step Counting & Activity Tracking:** Hardware-assisted pedometer running continuously inside an ultra-low-power MEMS accelerometer (`BMA400`) without waking the MCU.
* **Ambient Micro-Climate Telemetry:** On-wrist measurement of temperature, relative humidity, and barometric pressure (`BME280`), plus ambient light intensity (`LTR-303ALS-01`).
* **Multi-Sensor Sleep Duration Tracking:** Estimates sleep onset, wake time, and total sleep duration by correlating prolonged wrist inactivity, ambient darkness, and local environmental shifts.

---

## Prototype Gallery

| Working PCB + Reflective Display | Clear SLA Resin Case on Wrist (Rev 1.0) | Assembled SMD PCB Close-Up |
| :---: | :---: | :---: |
| ![Assembled PCB with Sharp Memory LCD](docs/images/prototype_display_working.jpg) | ![Clear SLA 3D-printed enclosure on wrist](docs/images/wrist_clear_sla_case.jpg) | ![View of the hand-soldered PCB (top)](docs/images/pcb_assembled_top.jpg) ![View of the hand-soldered PCB (bottom)](docs/images/pcb_assembled_bottom.jpg) |
| *Assembled PCB driving the 128×128 Sharp Reflective Memory LCD over SPI.* | *Rev 1.0 Clear SLA resin enclosure mounted on a strap with the PCB fitted inside.* | *Hand-soldered SMD board featuring `0402` passives, `UFQFPN-32` MCU, and `LGA` MEMS sensors.* |

---
<!--
## Engineering Highlights

| Domain | Implementation Summary |
| :--- | :--- |
| **End-to-End Hardware & Mechanical Design** | Complete custom schematic, BOM optimization, multi-layer SMD PCB layout (`0402` passives, `LGA`/`UFQFPN` packages), hand-soldered prototype, and custom **Clear SLA** 3D-printed wrist enclosure. |
| **Ultra-Low-Power Architecture** | Event-driven design built around **STM32U031K8U6** (Cortex-M0+), **RV-3028-C7** RTC (45 nA timekeeping), and autonomous sensor register buffering. |
| **Zero-CPU Display Maintenance** | The external RTC hardware clock output (`CLKOUT`) directly drives the display's `EXTCOMIN` liquid-crystal AC bias inversion pin, keeping the display alive while the MCU remains in deep sleep. |
| **DMA-Accelerated Graphics** | Full 128×128 monochrome frame buffer (`2 KB` SRAM) streamed over `SPI1` via **DMA**, minimizing CPU active time during 1-minute screen refreshes. |
| **Coin-Cell Peak Current Buffering** | High-capacitance `660 µF` tantalum reservoir bank (`3 × 220 µF`) mitigates the high internal resistance of the `CR2032` cell during haptic motor pulses and burst SPI transfers. |

---
-->

## How Will It Achieve ~1 Year on a CR2032 Battery

A standard `CR2032` lithium coin cell stores roughly `220–240 mAh` and exhibits high internal impedance. Running a sensor-equipped watch for 12 months requires an average system current below **25 µA**. The system achieves this through four architectural strategies:

1. **Autonomous Sensor Buffering & Sparse MCU Wakeups**
   Rather than polling sensors from the CPU, the watch delegates continuous data acquisition to peripheral hardware. The Bosch **BMA400** accelerometer operates in ultra-low-power self-wakeup mode, accumulating step counts and motion events in its internal registers and only asserting an external interrupt (`BMA_INT1` / `BMA_INT2`) at infrequent intervals or on significant motion events.
2. **Hardware-Driven Display Refresh (`RV-3028-C7` $\rightarrow$ Sharp Memory LCD)**
   Sharp Memory-in-Pixel LCDs include 1-bit latches inside every pixel, consuming virtually zero power when static, but require a continuous `1–64 Hz` alternating polarity signal (`EXTCOMIN` / `CLK_RTS`) to prevent DC bias degradation of the liquid crystal. Instead of waking the MCU to toggle a GPIO, the **RV-3028-C7 RTC** is programmed via its non-volatile EEPROM to output a hardware clock wave directly to the display connector—requiring **0% CPU involvement**.
3. **1-Minute Periodic RTC Interrupts & DMA Offloading**
   The MCU sleeps between user interactions and only wakes once per minute via the RTC hardware interrupt line (`CLK_INT`) to update the clock face and harvest buffered sensor registers. Frame buffer transfers over `SPI1` are offloaded to **DMA**, allowing the CPU core to stay idle during I/O bursts.
4. **High-Impedance Power Rail Stabilization**
   Drawing tens of milliamps for a haptic vibration pulse directly from a CR2032 would cause an immediate voltage drop and brownout reset. Three low-ESR `220 µF` Kyocera AVX tantalum capacitors (`C0`, `C14`, `C16`) act as a charge reservoir, supplying instantaneous peak current to the `DRV2605L` haptic driver while gently recharging from the coin cell.

---

## System Architecture

```mermaid
flowchart LR
    subgraph Power["Power Supply & Monitoring"]
        CR["CR2032 Coin Cell\n(MY-2032-01)"]
        CAP["660 µF Tantalum Bank\n(3 × 220 µF Low-ESR)"]
        VREF["Internal VREFINT\n(ADC1 Battery Monitor)"]
        CR --> CAP
    end

    subgraph MCU_Block["Core Controller"]
        MCU["STM32U031K8U6\nARM Cortex-M0+\n(UFQFPN-32)"]
    end

    subgraph SPI_Bus["SPI1 Bus (1 Mbps + DMA)"]
        LCD["Sharp 128×128\nMemory-in-Pixel LCD\n(CS: PB7, EN: PB4)"]
        BMA["Bosch BMA400\nUltra-Low-Power Accelerometer\n(CS: PA4)"]
        BME["Bosch BME280\nTemp / Humidity / Pressure\n(CS: PA5)"]
    end

    subgraph I2C_Bus["I2C1 Bus + Interrupts"]
        RTC["Micro Crystal RV-3028-C7\n±1 ppm Ultra-Low-Power RTC\n(0x52)"]
        LTR["Lite-On LTR-303ALS-01\nAmbient Light Sensor\n(0x29)"]
        DRV["TI DRV2605L\nHaptic Motor Driver\n(0x5A, EN: PB3)"]
    end

    subgraph UI_Block["User Interface & Debug"]
        SW["2× Tactile Buttons\nSW1 (PB1) & SW2 (PB0)"]
        LED["Night Frontlight LED\nBSS138 MOSFET (TIM1_CH1 PWM)"]
        UART["Single-Wire Debug UART\n(USART1 Half-Duplex PB6)"]
    end

    CAP ==>|VCC Rail| MCU
    MCU --- VREF

    MCU <-->|SPI1: PA1/PA6/PA7| LCD
    MCU <-->|SPI1: PA1/PA6/PA7| BMA
    MCU <-->|SPI1: PA1/PA6/PA7| BME

    MCU <-->|I2C1: PA9/PA10| RTC
    MCU <-->|I2C1: PA9/PA10| LTR
    MCU <-->|I2C1: PA9/PA10| DRV

    RTC -.->|CLK_RTS Hardware Signal| LCD
    RTC -.->|1-Min Wakeup: CLK_INT PA12| MCU
    BMA -.->|Motion/Steps: INT1/INT2 PA3/PA2| MCU
    LTR -.->|Light Threshold: LTR_INT PA11| MCU
    SW -.->|EXTI0_1 Wakeup| MCU
    MCU -->|PA8 PWM| LED
    MCU -->|PB6 TX| UART
```

---

## Hardware Design & Bill of Materials

The complete hardware design is located in the [`hardware/`](hardware/) directory, including production-ready Gerber files, a 3D STEP assembly model, the full schematic, and the Bill of Materials.

### Key Components

| Subsystem | Part Number | Package | Interface | Engineering Role & Selection Rationale |
| :--- | :--- | :--- | :--- | :--- |
| **Microcontroller** | `STM32U031K8U6` | `UFQFPN-32` (5×5 mm) | Core | Next-generation ultra-low-power ARM Cortex-M0+ (`64 KB` Flash, `12 KB` SRAM) featuring ultra-low stop currents and fast wakeup via MSI oscillator. |
| **Real-Time Clock** | `RV-3028-C7` | `SMD-8` (3.2×1.5 mm) | `I2C` (`0x52`) + `EXTI` | Industry-leading **45 nA** timekeeping current with **±1 ppm** factory-calibrated accuracy across temperature; drives LCD AC bias via `CLKOUT`. |
| **Accelerometer** | `Bosch BMA400` | `LGA-12` (2×2 mm) | `SPI` (4-wire) + `2× EXTI` | Ultra-low-power triaxial MEMS sensor (`< 1 µA` in low-power step detection) with integrated hardware step counter, activity recognition, and `1 KB` FIFO. |
| **Environmental Sensor** | `Bosch BME280` | `LGA-8` (2.5×2.5 mm) | `SPI` (4-wire) | Combined digital humidity, barometric pressure, and ambient temperature sensor for weather tracking and sleep micro-climate correlation. |
| **Ambient Light Sensor** | `LTR-303ALS-01` | `TDFN-6` (2×2 mm) | `I2C` (`0x29`) + `EXTI` | Dual-channel (visible + IR) digital light sensor with programmable threshold interrupts to detect darkness for sleep tracking and auto-backlight logic. |
| **Haptic Driver** | `TI DRV2605LDGST` | `VSSOP-10` | `I2C` (`0x5A`) + `GPIO` | Smart ERM/LRA haptic driver with built-in licensed Immersion TouchSense waveform library and hardware power-enable gate (`DRV_EN`). |
| **Display Interface** | `FH12-10S-0.5SH(55)` | `10-Pin 0.5mm FPC` | `SPI` + `CLK_RTS` | Connects the 128×128 Sharp Reflective Memory LCD with dedicated power switch (`DISP_EN`) and active-high chip select (`LCD_CS`). |

### Electronic Schematic

![Watch Schematic](hardware/schematic_preview.png)

* **PDF Schematic:** [`hardware/SCH_Schematic1_2026-11-18.pdf`](hardware/SCH_Schematic1_2026-11-18.pdf)
* **Interactive BOM Table:** [`hardware/BOM_Board1_PCB1_2026-11-18.csv`](hardware/BOM_Board1_PCB1_2026-11-18.csv)
* **3D CAD PCB Model:** [`hardware/3D_PCB1_2026-11-18.step`](hardware/3D_PCB1_2026-11-18.step)
* **Fabrication Gerbers:** [`hardware/Gerber_PCB1_2026-11-18.zip`](hardware/Gerber_PCB1_2026-11-18.zip)

---

## Two-Button User Interface State Machine

To keep the watch enclosure compact and mechanically simple, the physical interface uses only **two tactile switches**. Navigation across the entire watch UI—including the frontlight, countdown timer, alarm scheduler, and clock configuration—is governed by a deterministic finite state machine ([`watch-state-machine.drawio`](watch-state-machine.drawio)).

### Input Encoding Convention
Each state transition is triggered by a two-digit button gesture code **`[Left Button][Right Button]`**:
* `0` — Unpressed
* `1` — Single Press
* `2` — Double Press

*(For example: `10` = single press on Left button; `01` = single press on Right button; `02` = double press on Right button; `20` = double press on Left button).*

```mermaid
stateDiagram-v2
    [*] --> MainScreen

    state "Main Screen" as MainScreen
    state "Turn On Light" as TurnOnLight

    MainScreen --> TurnOnLight : 10
    TurnOnLight --> MainScreen : Auto-Return

    %% Timer Branch
    state "Timer Setup" as TimerSetup
    state "+5 min" as TimerPlus5
    state "-5 min" as TimerMinus5
    state "Start Timer" as StartTimer

    MainScreen --> TimerSetup : 01
    TimerSetup --> MainScreen : 20
    TimerSetup --> TimerPlus5 : 01
    TimerPlus5 --> TimerSetup
    TimerSetup --> TimerMinus5 : 10
    TimerMinus5 --> TimerSetup
    TimerSetup --> StartTimer : 02
    StartTimer --> MainScreen

    %% Alarm Branch
    state "Alarm Setup (Hours)" as AlarmHours
    state "+1 hour" as AlarmPlus1H
    state "-1 hour" as AlarmMinus1H
    state "Alarm Setup (Minutes)" as AlarmMinutes
    state "+5 min " as AlarmPlus5M
    state "-5 min " as AlarmMinus5M
    state "Schedule Alarm" as ScheduleAlarm

    MainScreen --> AlarmHours : 02
    AlarmHours --> MainScreen : 20
    AlarmHours --> AlarmPlus1H : 01
    AlarmPlus1H --> AlarmHours
    AlarmHours --> AlarmMinus1H : 10
    AlarmMinus1H --> AlarmHours
    AlarmHours --> AlarmMinutes : 02

    AlarmMinutes --> AlarmHours : 20
    AlarmMinutes --> AlarmPlus5M : 01
    AlarmPlus5M --> AlarmMinutes
    AlarmMinutes --> AlarmMinus5M : 10
    AlarmMinus5M --> AlarmMinutes
    AlarmMinutes --> ScheduleAlarm : 02
    ScheduleAlarm --> MainScreen

    %% Clock Setup Branch
    state "Clock Setup (Hours)" as ClockHours
    state "+1 hour " as ClockPlus1H
    state "-1 hour " as ClockMinus1H
    state "Clock Setup (Minutes)" as ClockMinutes
    state "+1 min" as ClockPlus1M
    state "-1 min" as ClockMinus1M

    MainScreen --> ClockHours : 20
    ClockHours --> MainScreen : 20
    ClockHours --> ClockPlus1H : 01
    ClockPlus1H --> ClockHours
    ClockHours --> ClockMinus1H : 10
    ClockMinus1H --> ClockHours
    ClockHours --> ClockMinutes : 02

    ClockMinutes --> ClockHours : 20
    ClockMinutes --> ClockPlus1M : 01
    ClockPlus1M --> ClockMinutes
    ClockMinutes --> ClockMinus1M : 10
    ClockMinus1M --> ClockMinutes
    ClockMinutes --> MainScreen : 02
```

---

## Project Status & Engineering Roadmap

This project has been developed over several months, covering system architecture, component research, schematic capture, PCB layout, SMD assembly, 3D-printed enclosure prototyping, and hardware bring-up firmware.

### Completed Milestones
- [x] **System Architecture & Power Budget Analysis:** Component selection tailored for `< 25 µA` average current draw on a `CR2032` battery.
- [x] **Schematic & Custom PCB Design:** Full schematic capture, 3D mechanical modeling, BOM preparation, and Gerber generation in [`hardware/`](hardware/).
- [x] **SMD PCB Assembly & Electrical Verification:** Hand-soldered the prototype board (`0402` passives, `UFQFPN-32` MCU, and `LGA` MEMS sensors) and verified power rails and display FPC connectivity.
- [x] **Enclosure CAD & Clear SLA 3D Printing (Rev 1.0):** Designed and 3D-printed the first enclosure iteration in transparent **Clear SLA resin**; verified wrist ergonomics, strap integration, and internal PCB fit.
- [x] **STM32U031K8U6 Clock & Peripheral Configuration:** Configured in STM32CubeMX ([`firmware/firmware.ioc`](firmware/firmware.ioc)) running on the internal `MSI` oscillator at `4 MHz` (Voltage Scale 2) with unused GPIOs placed in `GPIO_MODE_ANALOG` to eliminate leakage current.
- [x] **Hardware Bring-Up & Bus Verification Firmware ([`firmware/Core/Src/main.c`](firmware/Core/Src/main.c)):**

### Upcoming Milestones (In Progress)
- [ ] **Enclosure Revision:** Adjust internal display recess tolerances in CAD so the Sharp LCD panel sits flush inside the Clear SLA case alongside the PCB.
- [ ] **DMA-Driven SPI Display Pipeline:** Offload full `128 × 16 byte` frame buffer transfers (`disp_buffer`) to non-blocking DMA transactions.
- [ ] **UI State Machine & Watch Face Engine:** Implement the full two-button gesture decoder (single/double press timing via `LPTIM1`) and state machine defined in [`watch-state-machine.drawio`](watch-state-machine.drawio).
- [ ] **Deep-Sleep Power Management (`STOP 2` Mode):** Transition the main loop from active polling to `STOP` mode, waking solely on the 1-minute `RV-3028-C7` `CLK_INT` interrupt, button presses, or `BMA400` FIFO watermark interrupts.
- [ ] **Sleep Duration Estimation Algorithm:** Fuse `BMA400` wrist actigraphy, `LTR-303ALS-01` darkness detection, and `BME280` environmental readings to log nightly sleep duration.

---

## Repository Structure

```text
watch/
├── docs/
│   └── images/                          # Hardware & Clear SLA enclosure prototype photos
├── hardware/
│   ├── SCH_Schematic1_2026-11-18.pdf    # Electrical schematic (PDF)
│   ├── schematic_preview.png            # High-resolution schematic preview
│   ├── BOM_Board1_PCB1_2026-11-18.csv   # Complete Bill of Materials (UTF-8 CSV)
│   ├── 3D_PCB1_2026-11-18.step          # 3D CAD model of the assembled PCB
│   └── Gerber_PCB1_2026-11-18.zip       # Manufacturing Gerber & drill files
├── firmware/
│   ├── Core/
│   │   ├── Inc/
│   │   │   ├── main.h                   # Pin definitions & peripheral handles
│   │   │   ├── stm32u0xx_hal_conf.h     # HAL module configuration
│   │   │   └── stm32u0xx_it.h           # Interrupt handler prototypes
│   │   └── Src/
│   │       ├── main.c                   # Hardware bring-up, sensor drivers & LCD routines
│   │       ├── stm32u0xx_it.c           # EXTI0_1, EXTI2_3, EXTI4_15 ISR handlers
│   │       ├── stm32u0xx_hal_msp.c      # Low-level peripheral MSP init
│   │       └── system_stm32u0xx.c       # CMSIS system clock setup
│   ├── Drivers/                         # STM32U0xx HAL & ARM CMSIS drivers
│   ├── firmware.ioc                     # STM32CubeMX pinout & clock configuration
│   ├── Makefile                         # GNU Arm Embedded Toolchain build script
│   └── STM32U031xx_FLASH.ld             # Linker script (64 KB Flash / 12 KB RAM)
└── watch-state-machine.drawio           # Two-button UI state machine diagram (Draw.io)
```

---

## Building the Firmware

### Prerequisites
* **GNU Arm Embedded Toolchain** (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, `arm-none-eabi-size`)
* **GNU Make**
* *(Optional)* **STM32CubeMX** (for modifying [`firmware/firmware.ioc`](firmware/firmware.ioc)) or **IAR Embedded Workbench** ([`firmware/EWARM/`](firmware/EWARM/))

### Compile via Makefile
```bash
cd firmware
make -j$(nproc)
```
The compiled binaries (`firmware.elf`, `firmware.hex`, `firmware.bin`) will be generated in `firmware/build/`.

---

## Author

**Julian Metzger**  
*Applied Computer Science (B.Eng. Student), Warsaw University of Technology*  
*GitHub: [@julian428](https://github.com/julian428)*
