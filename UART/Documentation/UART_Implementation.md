\# UART Implementation — Smart Plant Monitor



\## 1. Objective



Implement bidirectional UART communication between an STM32 microcontroller and a PC-based virtual terminal. The system transmits machine telemetry and receives machine control commands.



\## 2. Development Environment



| Item | Configuration |

|---|---|

| IDE | STM32CubeIDE |

| Simulation | Proteus Design Suite |

| Simulation MCU | STM32F401RE |

| Physical MCU | STM32F446RE NUCLEO |

| Communication | UART |

| Baud rate | 115200 |

| Data format | 8-N-1 |



\## 3. Simulation Hardware Connections



| MCU Pin | Connection |

|---|---|

| PA9 | USART1 TX → Virtual Terminal RXD |

| PA10 | USART1 RX ← Virtual Terminal TXD |

| PA5 | LED through 330 Ω resistor |

| GND | Common ground |



\## 4. Functional Description



The application provides:

\- Periodic transmission of machine telemetry.

\- Machine event counter.

\- RPM indication.

\- Temperature display.

\- Machine operating status.

\- Command reception and acknowledgement.

\- LED activity indication.



\## 5. UART Commands



| Command | Function |

|---|---|

| START | Starts machine operation; RPM becomes 1450 |

| STOP | Stops machine operation; RPM becomes zero |

| RESET | Resets the counter and stops the machine |



\## 6. Telemetry Format



The transmitted message contains:



\- Counter

\- RPM

\- Temperature

\- Status



The current demonstration firmware uses a fixed temperature value of 42.8 °C. It is not a physical sensor measurement.



\## 7. Simulation and Physical Validation



The Proteus implementation uses the STM32F401RE simulation model. The physical implementation uses the STM32F446RE NUCLEO development board.



These are separate target configurations and their project files and evidence are maintained separately.



\## 8. Results



The UART terminal communication, command handling, telemetry transmission and LED activity indication were demonstrated.



Detailed screenshots and test observations are maintained in the Evidence directory.



\## 9. Limitations



\- Temperature is currently simulated.

\- The Proteus simulation model is STM32F401RE rather than STM32F446RE.

\- Physical validation is documented separately.



\## 10. Project Files



\- Proteus schematic: `Proteus/`

\- F401RE CubeIDE project: `STM32CubeIDE/Proteus\_F401RE/`

\- F446RE CubeIDE project: `STM32CubeIDE/Physical\_F446RE/`

\- Firmware binaries: `Firmware/`

\- Test evidence: `Evidence/`



