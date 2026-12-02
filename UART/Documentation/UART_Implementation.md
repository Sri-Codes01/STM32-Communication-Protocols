# UART â€” Smart Plant Monitor

## Result
UART command-and-telemetry operation was demonstrated in Proteus and on the physical NUCLEO-F446RE board. Keep simulation and physical evidence labelled separately.

## Configurations

| Parameter | Proteus simulation | Physical implementation |
|---|---|---|
| MCU | STM32F401RE model | STM32F446RE NUCLEO |
| UART peripheral | USART1 | USART2 (ST-LINK Virtual COM Port test) |
| TX/RX | PA9 / PA10 | PA2 / PA3 |
| Format | 115200, 8-N-1 | 115200, 8-N-1 |
| Activity LED | PA5 | As implemented on the board/test circuit |

## Functionality
- Sends machine counter, RPM, temperature and status periodically.
- Accepts `START`, `STOP` and `RESET` commands.
- `START` sets RUNNING and RPM to 1450; counter increments each second.
- `STOP` sets STOPPED and RPM to zero.
- `RESET` clears the counter and stops the machine.
- PA5 provides a visible activity indication in the Proteus circuit.

## Data limitation
The displayed 42.8 Â°C is a fixed demonstration value in the firmware, not a measured temperature-sensor reading.

## Simulation versus hardware
Proteus uses the STM32F401RE model. Physical UART validation uses the STM32F446RE NUCLEO board. The F401RE simulation is not presented as an F446RE simulation.

## Evidence
See `../Evidence/` and `../Proteus/Screenshots/`. Only mark individual tests passed when the corresponding screenshot or video has been captured.
