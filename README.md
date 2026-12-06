# STM32 Communication Protocols

UART, SPI and I2C laboratory activities implemented with STM32CubeIDE 1.19.0 and Proteus Design Suite 9.

## Activity status

| Activity | Implementation | Result |
|---|---|---|
| UART - PC Monitoring | USART communication with PC terminal; START, STOP and RESET commands; periodic process telemetry | Completed - Proteus and NUCLEO-F446RE demonstration |
| SPI - Process Data Logger | STM32F401RE SPI1 master communicating with W25Q32JV serial NOR Flash; Mode 0, 8-bit, MSB first, 4 MHz | Completed - full-duplex communication and captured timing waveform |
| I2C - Monitoring Display | I2C1 master, PCF8574A expander and 16x2 LCD; 100 kHz | Completed - Proteus display demonstration |

## SPI configuration

- MCU: STM32F401RE Proteus model
- SPI peripheral: SPI1, full-duplex master
- PA4: active-low chip select (CS)
- PA5: SCK
- PA6: MISO
- PA7: MOSI
- Mode 0: CPOL = 0, CPHA = 0
- Clock: 4 MHz (16 MHz source clock / prescaler 4)
- Memory: W25Q32JV, 32-Mbit serial NOR Flash

The W25Q32JV circuit and captured Mode 0 timing are included at `SPI/Evidence/W25Q32JV_SPI_Mode0_4MHz.jpg` and documented in `SPI/Documentation/SPI_Implementation.md`.

## Repository layout

- `UART/` - UART firmware, Proteus project, evidence and implementation notes.
- `SPI/` - SPI firmware projects, final Proteus project, evidence and implementation notes.
- `I2C/` - I2C LCD firmware, Proteus project, evidence and implementation notes.
- `Documentation/` - final academic report and protocol comparison.

## Software

- STM32CubeIDE 1.19.0
- Proteus Design Suite 9
- STM32F401RE Proteus target
- STM32F446RE NUCLEO physical board (UART activity)

The displayed temperature value of 42.8 °C is a fixed demonstration value, not a measured sensor reading.

## Final report

[STM32 Communication Protocols - Academic Laboratory Report](Documentation/STM32_Communication_Protocols_Report.pdf)
