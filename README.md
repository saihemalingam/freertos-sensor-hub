# FreeRTOS Sensor Hub

An RTOS-style sensor hub in C: I2C/SPI sensor drivers behind a HAL,
task-to-task communication over queues, moving-average filtering,
telemetry framing into a ring buffer, and a software watchdog — all
host-testable through a FreeRTOS shim and mock devices.

> Personal portfolio project by Sai Hema Lingam. Original code written for
> demonstration — no employer code or confidential material.

## Overview

```
AcquisitionTask ──xQueueSend──▶ [ sample queue ] ──xQueueReceive──▶ ProcessingTask
  I2C temp sensor                                                   range check
  SPI pressure sensor                                               moving average
                                                                    telemetry frame
                                                                          │
                                                              [ ring buffer ] ─▶ UART TX

Software watchdog: every task must kick within its tick budget;
watchdog_check() flags any stalled task.
```

## Features

- **HAL abstraction** (`src/hal.h`) — drivers depend on I2C/SPI
  function-pointer interfaces only. On target they bind to MCU peripheral
  drivers; on the host they bind to register-level mocks.
- **Sensor drivers** (`src/sensors.h/.c`) — TMP102-style I2C temperature
  sensor (12-bit, 0.0625 °C/LSB, integer milli-°C output) and an SPI
  pressure sensor (16-bit raw → pascals), integer math only.
- **Mock devices** (`src/mock_hal.h/.c`) — programmable temperature,
  pressure counts, and device-absent (NACK/bus-error) behavior for tests.
- **FreeRTOS shim** (`src/freertos_shim.h/.c`) — `xQueueSend` /
  `xQueueReceive` / `uxQueueMessagesWaiting` call shapes backed by
  fixed-size, allocation-free queues, plus a per-task software watchdog.
  On target, the same application code links against real FreeRTOS.
- **Application** (`src/sensor_hub.h/.c`) — acquisition, processing
  (range validation + 4-sample moving average), and telemetry packing
  (`AA <temp BE> <pressure BE> 55`) into a ring buffer; drop/fault
  counters for observability.
- **Ring buffer** (`src/ring_buffer.h/.c`) — fixed-capacity SPSC byte
  buffer with full/empty semantics (rejects on full, never overwrites).

## Architecture

| File | Responsibility |
|---|---|
| `src/hal.h` | I2C/SPI bus interfaces + status codes |
| `src/sensors.h/.c` | Temperature / pressure drivers |
| `src/mock_hal.h/.c` | Host mock devices for testing |
| `src/freertos_shim.h/.c` | Queues + software watchdog (host shim) |
| `src/ring_buffer.h/.c` | Telemetry byte buffer |
| `src/sensor_hub.h/.c` | Task steps and pipeline logic |
| `tests/test_sensor_hub.c` | Unit tests incl. stall/watchdog scenario |

## Build & run

```sh
make test     # gcc -std=c11 -Wall -Wextra -Werror, then run unit tests
```

## What it demonstrates

- RTOS application structure: tasks, queues, watchdog supervision
- Driver design with a clean HAL so firmware logic tests off-target
- Integer-only sensor conversion and filtering for small MCUs
- Fault handling: NACKs, out-of-range samples, queue-full drops, stalls
