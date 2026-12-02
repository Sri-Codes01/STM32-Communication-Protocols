# SPI â€” Process Data Logger

## Objective
Demonstrate SPI master communication to store process records in serial memory and read them back for verification.

## Required SPI configuration

| Parameter | Value |
|---|---|
| MCU | STM32F446RE physical target; STM32F401RE Proteus model |
| Peripheral | SPI1, full-duplex master |
| SCK | PA5 |
| MISO | PA6 |
| MOSI | PA7 |
| CS | PA4, active low, software controlled |
| Data size | 8 bits |
| CPOL / CPHA | Low / first edge (Mode 0) |
| Bit order | MSB first |
| Target clock | 4 MHz (only when SPI source clock is 16 MHz and prescaler is 4) |

## Proteus memory substitute
Proteus does not provide the exact W25Q32 model in the installed library. A 25LC256 EEPROM model was used as a clearly identified substitute for SPI transaction exercises. It is not equivalent to W25Q32 NOR Flash: the capacities, erase behaviour and command details differ.

The Proteus circuit connects PA4â†’CS, PA5â†’SCK, PA6â†’SO/MISO and PA7â†’SI/MOSI. The EEPROM WP and HOLD pins are tied high; hidden VCC is assigned to VCC and hidden VSS to GND.

## Debugging result â€” not passed
The STM32 successfully exchanged SPI status-register commands with the Proteus EEPROM model. Observed status values included `0x40` and `0x42`, indicating that the device model responded and the write-enable latch could be set. However, write/read byte comparison failed. Therefore, EEPROM data-storage verification in Proteus is **not passed** and must not be reported as successful.

The byte mismatch was repeatable after firmware changes. This may be a model/transaction compatibility issue, but the exact cause has not been proven. The firmware and result screenshot should be retained as diagnostic evidence, not a passing result.

## Physical implementation status
The physical target is STM32F446RE with W25Q32. No external W25Q32 device was available during this work, so JEDEC identification, erase, program and read-back on physical Flash have **not been performed**. A firmware build alone does not prove external-memory operation.

## Required evidence
- Proteus circuit screenshot.
- SPI logic-analyser capture of CS, SCK, MOSI and MISO, if captured.
- Terminal screenshot showing the read-back failure and diagnostics.
- Physical board test only when an actual W25Q32 is connected.

## Conclusion
SPI1 configuration and command/status communication were exercised in simulation. Full external-memory data verification remains incomplete because the Proteus EEPROM read-back failed and physical W25Q32 hardware was unavailable.
