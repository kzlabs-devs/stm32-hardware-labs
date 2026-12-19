# stm32-hardware-labs

Verified **STM32 bring-up labs** across **3 STM32 families** (`F103`, `G474`, `WB55`), designed for reproducible builds from `.ioc` configuration files and paired with precision vector board references from [`svg-hardware-library`](https://github.com/kzlabs-devs/svg-hardware-library).

---

## Hardware Matrix

| Project | MCU | Core | Board | Focus |
| :--- | :--- | :--- | :--- | :--- |
| **`stm32f103_blink`** | `STM32F103CBT6` | Cortex-M3 | BluePill Plus (WeAct) | Clock tree & GPIO bring-up |
| **`stm32f103_uart`** | `STM32F103CBT6` | Cortex-M3 | BluePill Plus (WeAct) | USART serial telemetry via USB/UART-to-BLE bridge |
| **`stm32g474_blink`** | `STM32G474CEU6` | Cortex-M4F | Mini Core (WeAct) | Clock tree & GPIO bring-up |
| **`stm32g474_uart`** | `STM32G474CEU6` | Cortex-M4F | Mini Core (WeAct) | USART serial telemetry via USB/UART-to-BLE bridge |
| **`stm32wb55_blink`** | `STM32WB55CGU6` | Cortex-M4F + M0+ | Dual-Core Wireless (WeAct) | Clock tree & GPIO bring-up |
| **`stm32wb55_uart`** | `STM32WB55CGU6` | Cortex-M4F + M0+ | Dual-Core Wireless (WeAct) | USART serial telemetry via USB/UART-to-BLE bridge |

> **Note:** The UART labs are tested with a wireless **USB/UART-to-BLE bridge** (`WeAct CH9143`). Custom `1:1 mm` SVG wiring diagrams for each UART bench setup are on the roadmap below.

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
