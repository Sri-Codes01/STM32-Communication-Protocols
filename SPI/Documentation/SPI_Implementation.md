# Activity 2 - SPI Process Data Logger

## Objective

Configure the STM32 as an SPI master and demonstrate full-duplex communication with the W25Q32JV serial NOR Flash.

## Configuration

| Parameter | Configuration |
|---|---|
| MCU | STM32F401RE model in Proteus |
| Peripheral | SPI1, full-duplex master |
| CS | PA4, active low |
| SCK | PA5 |
| MISO | PA6 |
| MOSI | PA7 |
| SPI mode | Mode 0 (CPOL = 0, CPHA = 0) |
| Data format | 8-bit, MSB first |
| Clock | 4 MHz (16 MHz source clock / prescaler 4) |
| External memory | W25Q32JV, 32-Mbit serial NOR Flash |

## Operation and result

The STM32F401RE operates as the SPI master and selects the W25Q32JV using the active-low CS signal. The captured timing shows CS held low for an eight-clock transfer. Clock pulses are present on SCK, while MOSI and MISO carry data concurrently, demonstrating full-duplex SPI communication in Mode 0 at 4 MHz.

**Result:** SPI full-duplex communication with the W25Q32JV was demonstrated using the configuration listed above.

## Evidence

**Figure 3. W25Q32JV SPI connection and captured Mode 0 timing at 4 MHz.**

![W25Q32JV SPI circuit and Mode 0 timing](../Evidence/W25Q32JV_SPI_Mode0_4MHz.jpg)
