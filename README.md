# STM32 Communication Protocols

Practical UART, SPI and I2C exercises using STM32CubeIDE and Proteus, with a Smart Plant Monitor application theme.

## Current results

| Protocol | Simulation | Physical F446RE | Status |
|---|---|---|---|
| UART | STM32F401RE Proteus model; USART1 PA9/PA10 | NUCLEO-F446RE UART test using USART2 PA2/PA3 | Demonstrated |
| SPI | STM32F401RE + 25LC256 EEPROM substitute | W25Q32 not connected; no external memory hardware available | Partial; read-back verification failed in Proteus |
| I2C | STM32F401RE + PCF8574A + 16Ã—2 LCD | No physical LCD/expander available | Proteus display demonstrated |

## Important implementation distinctions

- The Proteus MCU model is STM32F401RE; the physical development board is STM32F446RE NUCLEO. They are distinct targets.
- The displayed temperature of 42.8 Â°C is a fixed demonstration value, not a sensor measurement.
- 25LC256 is an SPI EEPROM substitute, not a W25Q32 NOR Flash equivalent. Its Proteus read-back comparison did not pass.
- No physical external Flash or LCD testing is claimed because those components were not available.

## Repository layout

- `UART/` â€” UART projects, firmware, evidence and documentation.
- `SPI/` â€” SPI Proteus/cube projects, firmware and diagnostic documentation.
- `I2C/` â€” I2C LCD simulation and documentation.
- `Documentation/` â€” overall protocol comparison and final status.
- `Media/` â€” demonstration videos, when recorded.

## Software
- STM32CubeIDE
- Proteus Design Suite 9
- Git / GitHub

## Student
- Name: Sri

See each activity's documentation folder for pin maps, configuration and validation status.
