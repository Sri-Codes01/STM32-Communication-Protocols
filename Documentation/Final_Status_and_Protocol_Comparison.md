# STM32 Communication Protocols â€” Status and Comparison

## Activity status

| Activity | Implementation | Result | Limitation |
|---|---|---|---|
| UART | Proteus F401RE + physical F446RE UART | Command and telemetry operation demonstrated | Temperature is a fixed demo value |
| SPI | Proteus F401RE + 25LC256 substitute | SPI status communication observed; read-back comparison failed | No physical W25Q32 available; full data verification incomplete |
| I2C | Proteus F401RE + PCF8574A + 16Ã—2 LCD | LCD display observed working | No physical LCD/PCF8574A hardware available |

## Protocol comparison

| Feature | UART | SPI | I2C |
|---|---|---|---|
| Signalling | TX and RX | SCK, MOSI, MISO, CS | SDA and SCL |
| Clocking | Asynchronous | Synchronous | Synchronous |
| Typical topology | Point-to-point | Master with selected peripheral(s) | Shared two-wire bus |
| Device selection | Usually dedicated link | Chip-select line | Address field |
| Demonstrated use | PC terminal telemetry/control | External memory interface exercise | LCD via I/O expander |

## Evidence policy
Simulation evidence and physical-board evidence are labelled separately. A firmware build or a transmitted command alone is not treated as proof of external-device storage/display operation. Unsuccessful or unperformed tests are reported explicitly.
