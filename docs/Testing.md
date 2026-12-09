# Testing and verification — final MQTT firmware

## Host-based unit tests (new actual execution)
The new `Unit_tests/MQTTTests` suite was compiled with GCC and Unity and run in the packaging environment. Result: **40 test cases, zero failures, zero ignored**. The test named `test_conversion_all_4096_inputs` checks all valid 12-bit raw counts within 0.001°C tolerance. The tests are not a target build or Renode execution. See the recorded stdout under `evidence/Unit_Test_Results/`.

| Test group | Count | Verified behavior |
|---|---:|---|
| MQTT initialization & connection callback | 6 | Broker settings, allocation/connection failure, retry after immediate initiation error, duplicate init guard, callback accepted/refused/disconnected |
| MQTT temperature publishing | 6 | Formatting, negative temperature, disconnected/stale connection, error counter, oversized payload |
| MQTT status publishing | 4 | Exact NORMAL and WARNING payload, disconnected/stale connection, publish error |
| Temperature timer and ADC callbacks | 8 | Timer start/delete/error, correct timer/ADC instance, ADC start error, ISR notification and missing task |
| Conversion and acquisition task | 4 | 4096 ADC values, queue send, full queue drop count, no notification |
| Updated processing task | 4 | Strict threshold, warning, empty receive, UART failure while continuing MQTT publish |
| Network initialization & link callback | 4 | LwIP start, static netif, registration failure, both link/interface conditions |
| Ethernet reception task and callback | 4 | ISR semaphore, invalid handle/null semaphore, periodic link check and conditional packet input |
| **Total** | **40** | **Pass** |

### Method and boundaries
The full `mqtt_app.c` is copied byte-for-byte from the final firmware; the application and network function bodies are extracted without modifying their logic. Host-specific definitions and fixture accessors allow testing without STM32 registers or a scheduler. The tests use hand-written fakes for HAL, FreeRTOS and LwIP, and use `setjmp/longjmp` to exit infinite task loops after one controlled iteration. These are controlled branch and interaction checks, not proof of actual task scheduling, mutex contention, network traffic, PHY behavior or time. The original Ceedling project is preserved unchanged. The new suite has a Ceedling configuration, but Ceedling was not installed in the packaging environment; the same test functions were actually run with the standalone Unity/GCC runner. The entire generated Ethernet driver and HAL/FreeRTOS/LwIP libraries are not individually unit tested. Test-only source must never be added to the target build.

## Earlier Renode UART-only integration (historical)
| Case | ADC (channel 1) | Observed °C | Warning | Result |
|---|---:|---:|---|---|
| IT-01 | 931 | 25.03 | No | Pass |
| IT-02 | 1055 | 35.02 | Yes | Pass |
| IT-03 | 992 | 29.94 | No | Pass |
| IT-04 | 993 | 30.02 | Yes | Pass |
| IT-05 | 620 | -0.04 | No | Pass |

These prior observations establish earlier temperature behavior, not MQTT delivery. Original historical screenshot evidence from the recovered evidence archive is preserved; not all five UART screenshots are present in that archive.

## Final MQTT integration (previously recorded evidence)
| Case | ADC (channel 8) | Observed payload | Status | Evidence |
|---|---:|---|---|---|
| V01 | 931 | 25.03 | NORMAL | E01 |
| V02 | 1117 | 40.01 | WARNING: Over-temperature | E02 |
| V03 | 993 | 30.02 | WARNING: Over-temperature | E03 |
| V04 | 992 | 29.94 | NORMAL (return below threshold) | E04 |

The screenshots, recorded build/broker excerpts and source/binary check are in `evidence/MQTT_Integration/`. They are prior evidence, not a fresh run during packaging. The final source and preserved ELF were supplied together in the ELN0006 submission archive. No target compilation or physical hardware run was performed here.

## ELN0006 requirement traceability
| Requirement | Implementation / verification |
|---|---|
| A1 meaningful input | ADC1 channel 8; injected raw counts |
| A2 useful output | MQTT measurement and status; recorded E01–E04 |
| A3 event handling | TIM2 and ADC callback, threshold comparison |
| A4 organized responsive code | Task/ISR separation, notification, queue, networking modules; real timing not measured |
| A5 basic tests | Normal/boundary/unusual observations, host tests and documented debugging |
| B1 timed activities | Nominal 1 s sampling and 100 ms link check; separate actual timing evidence pending |
| B5 priority/overload handling | Acquisition priority 2 vs processing 1, bounded queue; host test verifies drop branch; competing-work integration test pending |
| B6 interrupt-based capture | ISR-safe notification and repeated ADC samples; host callback tests and earlier functional evidence; direct target trace would strengthen |

## Debugging and known limitations
- Earlier scheduler startup defect: SVC handler was not mapped to FreeRTOS. Corrected exception routing and interrupt configuration; later simulation ran.
- MQTT originally published numeric temperature only. Added `MQTT_App_PublishStatus()` and threshold-dependent calls to `vTaskProcessTemperature()`; recorded screenshots show both topics.
- Empty simulator input can produce -50°C and NORMAL. This is an unusual-input observation, not successful invalid-sensor detection.
- Automatic reconnect after broker timeout/disconnect is incomplete. The new suite verifies callback state and immediate connect initiation failure cleanup; it does not claim reconnect after an established session fails.
- Dedicated timing/overload measurements, physical board validation, actual network recovery and sensor validity handling remain pending.
