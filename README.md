# FreeRTOS-Based Machine Health Monitoring and Warning System (STM32F407)

Multi-task embedded firmware built in **STM32CubeIDE** using **FreeRTOS (CMSIS-RTOS2)** to monitor machine temperature and vibration, classify health states, and trigger UART + buzzer alerts.

## Hardware & Pinout
| Signal | Sensor / Device | Pin / Bus | Notes |
| :--- | :--- | :--- | :--- |
| Temperature | AHT10 | `I2C1` (`0x38`) | 20-bit raw temp converted to °C |
| Vibration | SW-420 | `PA0` | Digital input with streak tracking |
| Warning Alert | Buzzer | `PA1` | Off / intermittent / continuous |
| Telemetry | Serial Monitor | `USART2` | `115200 8N1` status output |

## RTOS Pipeline
- **`Vsensor_task` (`Startsensortask`)**: Reads AHT10 and SW-420, pushes `MachineData` to `machineDataQueueHandle`.
- **`Vanalyticstask` (`Startanalyticstask`)**: Blocks on queue receive, classifies `STATE_NORMAL`, `STATE_WARNING`, and `STATE_FAULT` (including combined alerts).
- **`Vdisplaytask` (`Startdisplaytask`)**: Emits `USART2` logs and controls the `PA1` buzzer.

## Milestone Status & Roadmap
- **Completed:** 3-task RTOS architecture, AHT10 + SW-420 acquisition, threshold analytics, UART logs, `PA1` buzzer alerts.
- **Planned Extensions:** SCT-013-000 AC current conditioning and ThingSpeak IoT telemetry.
