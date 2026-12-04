# freertos-can-bcm

CAN-linked Body Control System with FreeRTOS: an STM32 body ECU and an ESP32 dashboard
exchange data over a 500 kbit/s CAN bus.

> Status: work in progress. Nothing has been tested on the real CAN bus yet.

## Team

| Member | Role | Area |
|---|---|---|
| Frannamm | STM32 core | CubeMX/.ioc, CAN driver, Rx/Tx tasks, Signal DB, integration |
| Aurora | ESP32 dashboard | TWAI, Rx/Ui/Display tasks, I2C display, timeout check |
| basilus00 | Application logic and quality | Sensor/Control/Log tasks, tests, MISRA review, report |

## What it does

- The STM32 reads a potentiometer (throttle) and buttons (doors, window), runs the body logic
  (courtesy light, window), and sends its status over CAN every 20 ms.
- The ESP32 shows the vehicle data on an I2C display, sends driver commands, and shows
  "ECU LOST" if the STM32 stops sending.

## Hardware

- STM32F407VGT6 board (8 MHz crystal, 168 MHz)
- ESP32-WROOM dev board
- 2 CAN transceivers, 2 x 120 ohm termination resistors
- I2C display, potentiometer, push buttons, LEDs

## CAN messages

| Message | ID | Sender | Period |
|---|---|---|---|
| VEHICLE_STATUS | 0x100 | STM32 | 20 ms |
| DRIVER_CMD | 0x300 | ESP32 | on button press |
| HEARTBEAT | 0x7F0 / 0x7F1 | STM32 / ESP32 | 100 ms |

Every frame has 8 bytes: byte 6 is a 4-bit rolling counter, byte 7 is a CRC-8.
Full layout: `shared/can_protocol.h` (single source of truth for both nodes).

## FreeRTOS features used

Preemptive priority scheduling, periodic tasks (`vTaskDelayUntil`), queues, ISR-to-task
handoff, mutex, software timers, event group, counting semaphore, gatekeeper tasks.
All RTOS objects on the STM32 use static allocation.

## Repository layout

```
shared/        can_protocol.h (used by both nodes)
stm32_node/    STM32CubeIDE project
esp32_node/    ESP-IDF project
docs/          diagrams, task tables, test plan and results, MISRA record
```

## Build: STM32

1. Install STM32CubeIDE [version 1.18.1 used].
2. File > Import > Existing Projects into Workspace > select `stm32_node`
   (untick "Copy projects into workspace").
3. Include path must contain `${ProjDirPath}/../shared`.
4. Build with Ctrl+B.

## Build: ESP32

[Work in progress: ESP-IDF version, `idf.py set-target esp32`, `idf.py build`, `idf.py flash monitor`,
 pin assignments.]

## Working rules

- Work on your own branch, open a pull request, and have someone else review it.
- Only the STM32 core owner edits `.ioc`, `main.c`, `freertos.c`.
- Changes to `shared/can_protocol.h` need the agreement of all three members.
- Each member uses their own Git name and their own GitHub noreply email.
- Do not commit build outputs (`Debug/`, `build/`, `.elf`).

## Coding standard

Own code follows MISRA C:2023 guidelines (reviewed by hand, not tool-verified).
Vendor and generated code is excluded. See `docs/misra/`.

## Test scenarios (results not yet measured)

1. Throttle value reaches the display
2. Driver button moves the window LED
3. Courtesy light turns off 10 s after the last door closes
4. Unplugged node: "ECU LOST" within 3 periods
5. Frozen counter is detected
6. Corrupted frame (wrong CRC) is rejected

## Status

- [ ] Shared protocol header agreed
- [ ] STM32 CAN loopback working
- [ ] STM32 tasks working with the Signal DB
- [ ] ESP32 TWAI and display working
- [ ] Real bus connected
- [ ] Test results recorded
- [ ] Report finished
test task 2