# STM32 Communication Protocols

Implementation and simulation of **UART, SPI and I²C communication protocols** using STM32 microcontrollers, STM32CubeIDE and Proteus Design Suite.

## Project Overview

This project demonstrates three commonly used serial communication protocols through practical embedded-system implementations.

The project uses a common industrial monitoring theme, **Smart Plant Monitor**, to demonstrate communication between an STM32 microcontroller and external interfaces.

### Objectives

- Implement UART communication with a PC-based virtual terminal.
- Implement SPI communication with external Flash memory.
- Implement I²C communication with a character LCD.
- Develop and test firmware using STM32CubeIDE.
- Simulate circuits and verify communication behaviour using Proteus.

## Hardware and Software

### Hardware
- STM32F446RE NUCLEO development board (physical implementation)
- STM32F401RE MCU model (Proteus simulation)
- LEDs and current-limiting resistors
- Additional peripherals for SPI and I²C activities

### Software
- STM32CubeIDE
- Proteus Design Suite
- Git and GitHub
- Serial terminal software

## Project Activities

| Protocol | Application | Status |
|---|---|---|
| UART | PC-based Smart Plant Monitoring | Completed |
| SPI | External Flash Process Data Logger | Pending |
| I²C | Real-Time Monitoring Display | Pending |

## 1. UART — Smart Plant Monitoring

### Description

The STM32 communicates with a PC terminal using USART1. It transmits machine information and accepts commands from the terminal.

### Configuration

| Parameter | Configuration |
|---|---|
| Protocol | UART |
| Peripheral | USART1 |
| TX | PA9 |
| RX | PA10 |
| Baud rate | 115200 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| LED indicator | PA5 |

### Features

- Periodic machine telemetry transmission
- Machine counter
- RPM indication
- Temperature display
- START, STOP and RESET commands
- LED activity indication on PA5

**Note:** The displayed temperature of 42.8 °C is currently a simulated firmware value.

### Proteus and Physical Implementation

- Proteus simulation uses the STM32F401RE model.
- Physical validation uses the STM32F446RE NUCLEO board.

These are separate implementation environments and are documented accordingly.

### Evidence

See the `UART/` directory for:
- Proteus schematic
- STM32CubeIDE source project
- Firmware binary
- Simulation screenshots
- Observation records
- Demonstration video

## 2. SPI — External Flash Data Logger

**Status:** Pending implementation.

Planned functionality:
- Periodically acquire process data.
- Store records in external SPI Flash memory.
- Read records back.
- Verify stored data.

## 3. I²C — Real-Time Monitoring Display

**Status:** Pending implementation.

Planned functionality:
- Interface a 16×2 LCD using I²C.
- Display temperature, RPM and machine status.
- Periodically refresh the display.

## Repository Structure

```text
UART/                 UART implementation and evidence
SPI/                  SPI implementation and evidence
I2C/                  I2C implementation and evidence
Documentation/        Reports and technical documentation
Media/                Demonstration videos
```

## How to Use

1. Clone or download this repository.
2. Open the relevant STM32CubeIDE project.
3. Build the firmware.
4. Open the corresponding Proteus project.
5. Load the generated firmware binary into the simulated MCU.
6. Run the simulation and follow the activity-specific instructions.

## Authors

- Name: SRICHARAN

## Acknowledgements

Developed as part of an academic STM32 communication protocols assignment.

## License

MIT License, subject to institutional submission requirements.
