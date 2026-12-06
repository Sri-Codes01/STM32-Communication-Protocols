# STM32 Communication Protocols - Activity Status and Comparison

## Activity status

| Activity | Implementation | Result |
|---|---|---|
| UART | PC monitoring and command control using USART | Completed; Proteus and NUCLEO-F446RE demonstration |
| SPI | SPI1 full-duplex communication with W25Q32JV NOR Flash | Completed; Mode 0, 4 MHz waveform captured |
| I2C | PCF8574A I/O expander driving a 16x2 LCD | Completed; Proteus display demonstration |

## Protocol comparison

| Feature | UART | SPI | I2C |
|---|---|---|---|
| Clocking | Asynchronous | Synchronous | Synchronous |
| Signal lines | TX, RX | SCK, MOSI, MISO, CS | SDA, SCL |
| Device selection | Dedicated link | Chip-select line | Device address |
| Topology | Usually point-to-point | Master with selected peripheral(s) | Shared two-wire bus |
| Demonstrated use | PC telemetry and command control | W25Q32JV serial Flash communication | LCD through I/O expander |

## Conclusion

The three laboratory activities demonstrate UART, SPI and I2C communication using STM32 microcontrollers. UART provides PC telemetry and command control, SPI demonstrates full-duplex communication with W25Q32JV serial NOR Flash in Mode 0 at 4 MHz, and I2C drives a 16x2 LCD through a PCF8574A expander.

The process-monitoring temperature value shown in the demonstrations is a fixed firmware value of 42.8 °C.
