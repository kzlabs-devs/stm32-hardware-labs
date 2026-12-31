# stm32-hardware-labs

Verified **STM32 bring-up labs** across **4 STM32 families** (`F103`, `F411`, `G474`, `WB55`), designed for reproducible builds from `.ioc` configuration files and paired with precision vector board references from [`svg-hardware-library`](https://github.com/kzlabs-devs/svg-hardware-library).

---

## Hardware Matrix

| Project | MCU | Core | Board | Focus |
| :--- | :--- | :--- | :--- | :--- |
| **`stm32f103_blink`** | `STM32F103CBT6` | Cortex-M3 | BluePill Plus (WeAct) | Clock tree & GPIO bring-up (`PB2` LED) |
| **`stm32f103_uart`** | `STM32F103CBT6` | Cortex-M3 | BluePill Plus (WeAct) | USART serial telemetry (`115200 8N1`) |
| **`stm32f103_oled`** | `STM32F103CBT6` | Cortex-M3 | BluePill Plus (WeAct) | `SSD1306 128×64` `I2C1 400 kHz + DMA` · KVG FlipClock |
| **`stm32f411_blink`** | `STM32F411CEU6` | Cortex-M4F | Black Pill | Clock tree & GPIO bring-up (`PC13` LED) |
| **`stm32f411_uart`** | `STM32F411CEU6` | Cortex-M4F | Black Pill | USART serial telemetry (`115200 8N1`) |
| **`stm32f411_oled`** | `STM32F411CEU6` | Cortex-M4F | Black Pill | `SSD1306 128×64` `I2C1 400 kHz + DMA` · KVG FlipClock |
| **`stm32g474_blink`** | `STM32G474CEU6` | Cortex-M4F | Mini Core (WeAct) | Clock tree & GPIO bring-up (`PC6` LED) |
| **`stm32g474_uart`** | `STM32G474CEU6` | Cortex-M4F | Mini Core (WeAct) | USART serial telemetry (`115200 8N1`) |
| **`stm32g474_oled`** | `STM32G474CEU6` | Cortex-M4F | Mini Core (WeAct) | `SSD1306 128×64` `I2C1 400 kHz + DMA` · KVG FlipClock |
| **`stm32g474_st7735`** | `STM32G474CEU6` | Cortex-M4F | Mini Core (WeAct) | `ST7735S 80×160 IPS RGB565` `SPI1 10.6 MHz + DMA` · Lixie/Nixie clock (5-palette smooth cycling) |
| **`stm32wb55_blink`** | `STM32WB55CGU6` | Cortex-M4F + M0+ | Dual-Core Wireless (WeAct) | Clock tree & GPIO bring-up (`PE4` LED) |
| **`stm32wb55_uart`** | `STM32WB55CGU6` | Cortex-M4F + M0+ | Dual-Core Wireless (WeAct) | USART serial telemetry (`115200 8N1`) |
| **`stm32wb55_oled`** | `STM32WB55CGU6` | Cortex-M4F + M0+ | Dual-Core Wireless (WeAct) | `SSD1306 128×64` `I2C1 400 kHz + DMA` · KVG FlipClock |

---

## Display Benchmarks (Live UART Telemetry, `-O0` Debug)

| Project | Display / Bus | Clock (`HCLK`) | FPU | **Measured FPS** |
| :--- | :--- | :---: | :---: | :---: |
| **`stm32g474_oled`** | `SSD1306 128×64` · `I2C1 400 kHz + DMA` (`1 KB`/frame) | `170 MHz` | Yes | **`34.0 – 35.0 FPS`** |
| **`stm32f411_oled`** | `SSD1306 128×64` · `I2C1 400 kHz + DMA` (`1 KB`/frame) | `100 MHz` | Yes | **`31.5 – 33.0 FPS`** |
| **`stm32wb55_oled`** | `SSD1306 128×64` · `I2C1 400 kHz + DMA` (`1 KB`/frame) | `64 MHz` | Yes | **`27.5 – 28.9 FPS`** |
| **`stm32f103_oled`** | `SSD1306 128×64` · `I2C1 400 kHz + DMA` (`1 KB`/frame) | `72 MHz` | No | **`19.8 – 20.4 FPS`** |
| **`stm32g474_st7735`** | `ST7735S 80×160 IPS` · `SPI1 10.6 MHz + DMA` (`25.6 KB`/frame) | `170 MHz` | Yes | **`25.3 – 25.4 FPS`** *(color cycle + flicker)* · **`31.0 – 31.3 FPS`** *(anti-aliased flip clock)* |

> **Note:** The UART labs are tested with a wireless **USB/UART-to-BLE bridge** (`WeAct CH9143`) and standard USB-UART adapters at `115200 8N1`. Custom `1:1 mm` SVG wiring diagrams for each UART bench setup are on the roadmap below.

---

## Repository Hygiene & Reproducibility

Generated STMicroelectronics `Drivers/` (CMSIS + HAL), `Debug/` binaries, `.metadata/`, and local `*.launch` files are intentionally excluded via `.gitignore` so the repository stays lightweight (`< 1 MB`) and contains only authored code, linker scripts, and CubeMX configurations.

### Building Any Lab

1. Open **STM32CubeIDE** (or **STM32CubeMX**).
2. Import the desired project folder (or open its `*.ioc` file).
3. Run **Project → Generate Code** to restore the matching ST HAL/CMSIS `Drivers/` automatically.
4. Build and flash via **ST-LINK / SWD**.

---

## Planned Additions

- [ ] Custom `1:1 mm` **SVG wiring diagrams** for `F103`, `G474`, and `WB55` UART labs paired with the `WeAct CH9143` USB/UART-to-BLE bridge.
- [ ] Serial test logs / pinout quick-reference tables per board.
- [ ] Bring-up labs for incoming MCUs (`STM32C552`, `STM32WBA65`, `NUCLEO-F401RE`).

---

## Companion Vector References

Board-level `1:1 mm` SVG pinouts and footprints for these MCUs live in [`kzlabs-devs/svg-hardware-library`](https://github.com/kzlabs-devs/svg-hardware-library).

---

## License

MIT — © 2026 **Kaze Labs**
