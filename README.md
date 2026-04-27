# STM32 FreeRTOS Palettiser Controller

A bare-metal **FreeRTOS** application on the **STM32F072RB** (Nucleo-64) that controls a full automated palletizing production line simulated in **Factory I/O**. The firmware orchestrates 20 actuators and monitors 13 sensors through a custom UART/DMA serial bridge, using a 9-task RTOS architecture with a Publish/Subscribe sensor notification pattern.

> **Simulation tool:** [Factory I/O](https://factoryio.com/) — a real-time 3D industrial simulation environment. Communication between the STM32 and the simulation is handled by a Python-based serial bridge (provided by the course instructor), using a framed binary protocol over USART2.

---

## Features

- **9 concurrent FreeRTOS tasks** with carefully assigned priorities covering the full production flow
- **Custom Publish/Subscribe mechanism** for asynchronous sensor event notification between tasks
- **USART2 + DMA** (TX: one-shot, RX: circular) for zero-CPU serial communication with Factory I/O
- **DMA-to-task synchronization** via `vTaskNotifyGiveIndexedFromISR()` in the DMA TC interrupt handler
- **Indexed task notifications** (3 slots per task) for fine-grained inter-task signalling without mutexes
- **Power optimization**: CPU utilization ~1.4% at 8 MHz; idle hook uses `__WFE()` (Sleep mode), reducing current from ~14.5 mA to ~2.4 mA
- **Stack dimensioning**: each task allocated with a minimum 25-word free margin, verified with Tracealyzer

---

## Hardware

| Component | Details |
|---|---|
| MCU | STM32F072RB (Nucleo-64) |
| System Clock | 8 MHz (HSE bypass, PLL disabled for power saving) |
| Factory I/O Link | USART2 @ 115200 baud — TX: PA2 (AF1), RX: PA3 (AF1) |
| TX DMA | DMA1 Channel 4 (one-shot, interrupt on TC) |
| RX DMA | DMA1 Channel 5 (circular, 14-byte frame) |
| LED | PA5 (push-pull output) |
| User Button | PC13 (input, no pull) |

---

## System Architecture

### Task Overview

| Task | Priority | Role |
|---|---|---|
| `vTaskRead` | 9 | Periodic sensor polling (10 Hz) + Publish/Subscribe engine |
| `vTaskWrite` | 8 | Event-driven actuator command transmission via DMA |
| `vTask_Porte` | 7 | Gate control — critical synchronization with elevator |
| `vTask_Ascenseur` | 6 | Multi-floor elevator transport |
| `vTask_Poussoir` | 5 | Row formation (2 boxes per push) |
| `vTask_Bloqueur` | 4 | Entry flow regulation |
| `vTask_Distribution_Cartons` | 3 | Box batch generation (2 per cycle) |
| `vTask_Chargement_Palettes` | 2 | Pallet loading conveyor management |
| `vTask_Distribution_Palettes` | 1 | Initial pallet distribution |

Priority ordering follows the **inverted physical flow**: communication tasks take precedence, then downstream production stages.

### Inter-task Communication

Two FreeRTOS queues handle all inter-task messaging:

- **`xCommandQueue`** — carries `com_message_t {tag, msk, values}` structs from business tasks to `vTaskWrite`. Actuator state is maintained as a 32-bit shadow register; each command applies a bitmask update.
- **`xSubscribeQueue`** — carries `subscribe_message_t {task_handle, sensor_msk, sensor_state}` structs from business tasks to `vTaskRead`. The `vTaskRead` engine scans the subscription table at 10 Hz and notifies the subscriber when the expected sensor state is detected.

**Publish/Subscribe specifics:** When a task re-subscribes for the same sensor with a new state, the old subscription is replaced in the table. This handles missed rapid transitions (e.g., OFF → ON faster than the 10 Hz polling window).

### DMA–Task Synchronization

```
vTaskWrite                     DMA1 CH4                    ISR
   |                              |                          |
   |-- configure CNDTR, enable -->|                          |
   |-- enable USART2 DMAT ------->|                          |
   |-- ulTaskNotifyTakeIndexed -->|   [transfer complete]    |
   |         (blocked)            |-- DMA_ISR_TCIF4 -------->|
   |                              |             vTaskNotifyGiveIndexedFromISR()
   |<-------- unblocked ----------+----------------------------|
   |-- disable DMA & DMAT ------->|
```

RX uses DMA1 Channel 5 in **circular mode** — `rx_dma_buffer[14]` is continuously updated with no CPU involvement, and `vTaskRead` reads it directly at each 10 Hz tick.

---

## Factory I/O Protocol

Communication uses a fixed-length framed binary protocol over UART:

```
Sensors  frame (RX): [0xA8][DATA0][DATA1][DATA2][DATA3][CRC]['\n']  — 7 bytes
Actuators frame (TX): [0xAD][DATA0][DATA1][DATA2][DATA3][CRC]['\n']  — 7 bytes
Update   frame (TX): [0xA3]['\n']                                     — 2 bytes
```

The 32-bit sensor/actuator state is packed into 4 bytes. Each bit corresponds to a named signal defined in `factory_io.h` with `_ON`, `_OFF`, and `_MSK` macros for safe bitfield manipulation.

---

## Production Sequence

```
Distribution Palettes  ──►  Chargement Palettes  ──►  Ascenseur
        ▲                                                  │
        │                                                  ▼
Distribution Cartons  ──►  Bloqueur  ──►  Poussoir  ──►  Porte
```

Each business task follows this generic pattern:
1. Block on incoming task notification (`ulTaskNotifyTakeIndexed`)
2. Send actuator command to `xCommandQueue`
3. Subscribe to expected sensor state via `xSubscribeQueue`
4. Block until `vTaskRead` publishes the sensor event
5. Send outgoing task notification(s) to downstream task(s)

---

## Power Optimization Results

| Configuration | Current |
|---|---|
| 48 MHz, no low-power | ~14.5 mA |
| 8 MHz, no low-power | ~3.8 mA |
| 8 MHz + Sleep (`__WFE`) | ~2.4 mA |

The idle hook (`vApplicationIdleHook`) puts the core into Sleep mode on each idle tick, waking on the next RTOS event or peripheral interrupt.

---

## Project Structure

```
nucleo_64_F072_FreeRTOS_Palettiseur/
├── app/
│   └── src/
│       └── main.c              # FreeRTOS tasks, queues, system clock config
├── bsp/
│   └── src/
│       ├── bsp.c / bsp.h       # GPIO, USART2+DMA init (LED, button, console)
│       ├── factory_io.c / .h   # Protocol framing, sensor/actuator API
│       └── delay.c / delay.h   # Software delays (tuned for 48 MHz)
├── FreeRTOS/                   # FreeRTOS kernel source
├── FreeRTOSConfig.h            # RTOS configuration (9 priorities, 7 KB heap, idle hook)
├── Simulation/
│   └── Palletizer_1_4.factoryio  # Factory I/O scene file
└── stm32f0xx_it.c              # DMA1 CH4/5/6/7 interrupt handler
```

---

## Build & Flash

The project targets **STM32CubeIDE** (Eclipse-based, GCC ARM toolchain).

1. Clone the repository:
   ```bash
   git clone https://github.com/lucasmusumeci/nucleo_64_F072_FreeRTOS_Palettiseur.git
   ```
2. Open STM32CubeIDE → **File > Import > Existing Projects into Workspace**.
3. Build with **Ctrl+B**, flash via ST-Link with **Run > Debug**.
4. Open Factory I/O, load `Palletizer_1_4.factoryio`, connect the serial bridge, press the user button on the Nucleo to start.

*Project report: [Rapport_Palettiseur.pdf](Rapport_Palettiseur.pdf)*
