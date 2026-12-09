# Final architecture — temperature monitoring with MQTT

## 1. End-to-end system
```mermaid
flowchart TD
 A[Simulated TMP36 analog input] --> B[TIM2 periodic update / ADC1 channel 8]
 B --> C[ADC completion ISR: raw ADC value]
 C -->|xTaskNotifyFromISR| D[ReadTemp task / priority 2]
 D -->|ADC_To_Temperature| E[FreeRTOS queue / 10 floats]
 E --> F[ProcessTemp task / priority 1]
 F --> G[Threshold: temperature > 30 C]
 F --> H[MQTT_App_PublishTemperature]
 G --> I[MQTT_App_PublishStatus]
 F -.-> U[USART2 diagnostics]
 H --> J[LwIP TCP/IP core]
 I --> J
 J --> K[STM32 Ethernet MAC / RMII]
 K <--> L[Renode virtual Ethernet switch]
 L <--> M[Windows TAP / 192.168.100.1]
 M <--> N[Mosquitto broker / TCP 1883]
 N --> O[Supervisor MQTT subscriber]
```

## 2. Startup sequence
`main()` initializes hardware and creates the queue and tasks. `vTaskStartScheduler()` starts FreeRTOS. `vTaskStartTime()` starts TIM2 then deletes itself. `vTaskNetworkInit()` invokes `MX_LWIP_Init()` and deletes itself. The TCP/IP initialization callback `TCPIP_Init_Done()` registers a static IPv4 network interface and link callback. When the interface and physical link are up, `ethernet_link_status_updated()` invokes `MQTT_App_Init()`. `MQTT_ConnectionCallback()` records acceptance or failure/disconnection.

## 3. Temperature data path
TIM2 has a nominal 1 s period. `HAL_TIM_PeriodElapsedCallback()` starts ADC1 conversion via `HAL_ADC_Start_IT()`. On completion, `HAL_ADC_ConvCpltCallback()` reads the sample and uses `xTaskNotifyFromISR(..., eSetValueWithOverwrite, ...)` and `portYIELD_FROM_ISR()` to wake the acquisition task. The task converts the raw value using `(raw / 4095.0f * 3.3f - 0.5f) * 100.0f`. It attempts a zero-wait queue send; on failure `ulDroppedSamples` increments. A pending notification may be overwritten by a newer sample; this is distinct from queue rejection.

`vTaskProcessTemperature()` receives a float, prints diagnostics, compares strictly greater than 30.0°C, and publishes temperature plus status. Exact threshold 30.0°C is NORMAL. Values 29.94 and 30.02°C lie on opposite sides. No physical motor or actuation is implemented.

## 4. Network architecture
| Layer | Implementation |
|---|---|
| Application | MQTT client, QoS 0, non-retained messages |
| Transport/network | LwIP TCP/IP, static IPv4 192.168.100.2/24 |
| Link | Ethernet MAC with RMII, Renode switch, Windows TAP 192.168.100.1/24 |
| Broker | Mosquitto, TCP port 1883 |
| Supervisor | `mosquitto_sub` subscribing to `#` or `motor/#` |

Topics: `motor/temperature` sends a two-decimal numeric string; `motor/status` sends `NORMAL` or `WARNING: Over-temperature`. The historical topic names and client ID `STM32_Motor_Monitor` are retained for compatibility, not motor implementation. MQTT keep-alive is 60 s. Publishing uses the LwIP core mutex and rechecks connectivity. `ERR_OK` records request acceptance only. Ethernet RX interrupt wakes `EthernetRxTask` via a semaphore; the task handles link monitoring (100 ms nominal check) and passes frames to LwIP outside interrupt context.

## 5. Design changes after MQTT integration
- ADC input moved from PA1/IN1 to PB0/IN8; USART2 TX moved to PD5 to avoid Ethernet RMII pin conflict.
- Integrated LwIP middleware, native FreeRTOS system port and Ethernet driver.
- Added one-time network initialization task, TCP/IP thread, Ethernet RX task and MQTT connection/publish functions.
- Updated processing task to send both measurement and status; UART retained for diagnostic counters.
- Final scope reduced to temperature monitoring; no motor-control code or physical shutdown demonstration.

## 6. Known limits
An empty Renode ADC sample queue can produce raw zero, interpreted as -50°C and NORMAL. The firmware has no separate validity signal for that condition. Pausing simulation for an extended time can cause broker timeout; automatic reconnect is not fully implemented. The configured timing is not a measured real-time guarantee.
