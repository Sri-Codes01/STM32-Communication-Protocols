# I2C â€” Real-Time Monitoring Display

## Objective
Interface a 16Ã—2 character LCD through a PCF8574A I2C I/O expander and periodically display process information.

## Configuration

| Parameter | Value |
|---|---|
| Simulation MCU | STM32F401RE model |
| Physical target MCU | STM32F446RE (not physically validated with LCD hardware) |
| Peripheral | I2C1 master |
| SCL | PB8 |
| SDA | PB9 |
| Bus speed | 100 kHz, standard mode |
| Address pins A0/A1/A2 | GND |
| PCF8574A 7-bit address | 0x38 |
| STM32 HAL shifted address | 0x70 |

## Wiring
- PB8 â†’ PCF8574A SCL (pin 14).
- PB9 â†’ PCF8574A SDA (pin 15).
- 4.7 kÎ© pull-up from SCL to 3.3 V.
- 4.7 kÎ© pull-up from SDA to 3.3 V.
- PCF8574A VDD â†’ 3.3 V; VSS â†’ GND.
- A0, A1 and A2 â†’ GND.
- PCF8574A P0/P1/P2 â†’ LCD RS/RW/E.
- PCF8574A P4/P5/P6/P7 â†’ LCD D4/D5/D6/D7.
- LCD VSS â†’ GND; VDD â†’ 5 V; VEE â†’ 10 kÎ© potentiometer wiper.
- Potentiometer outer terminals â†’ 5 V and GND. LCD backlight wiring as shown in the final Proteus schematic.

## Firmware behaviour
The firmware scans the PCF8574A address range and initialises the LCD in 4-bit mode. It displays temperature, RPM and status, refreshing approximately once per second.

The demonstration values are RPM = 1450 and temperature = 42.8 Â°C. Temperature is a fixed demonstration value, not a measured sensor reading.

## Result
The LCD display was observed working in Proteus after correcting the PCF8574A address to 0x38 (HAL address 0x70), adding the SCL/SDA pull-ups and adjusting LCD contrast using the potentiometer.

## Physical limitation
No physical LCD or PCF8574A module was available for connection to the NUCLEO-F446RE. Therefore, the I2C LCD demonstration is a Proteus simulation result, not a physical-board LCD validation.

## Evidence
Save the final working Proteus screenshot to `I2C/Evidence/I2C_LCD_Simulation.png` and the final schematic/project in `I2C/Proteus/`.
