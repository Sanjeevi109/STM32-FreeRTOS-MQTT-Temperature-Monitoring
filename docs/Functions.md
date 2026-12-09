# Final firmware functions and unit-test inventory

The six original temperature functions remain the core application. The MQTT version extends these with network initialization, status and measurement publishing, and Ethernet reception. The exact original source is in `Firmware/RTOS_temp`; test snapshots are in `Unit_tests/MQTTTests/snapshot/`.

| Function | File | Role / test group |
|---|---|---|
| `vTaskStartTime()` | Core/Src/main.c | Start TIM2 once and delete task; timer success and error tests |
| `HAL_TIM_PeriodElapsedCallback()` | main.c | Start ADC interrupt conversion only for TIM2; instance and failure tests |
| `HAL_ADC_ConvCpltCallback()` | main.c | Read ADC, notify acquisition task, request yield; valid/invalid handle and missing task tests |
| `ADC_To_Temperature()` | main.c | Convert ADC to Celsius; all 4096 inputs |
| `vTaskReadTemperature()` | main.c | Wait for raw notification, convert, send queue; full queue and missing notification tests |
| `vTaskProcessTemperature()` | main.c | Receive sample, evaluate threshold, UART diagnostics, publish temperature and status; four new tests |
| `MQTT_App_Init()` | Core/Src/mqtt_app.c | Allocate client and start broker connection; success, allocation, immediate error, duplicate tests |
| `MQTT_ConnectionCallback()` | mqtt_app.c | Record acceptance/refusal/disconnection; tested through callback captured by fake connect |
| `MQTT_App_PublishTemperature()` | mqtt_app.c | Format and send numeric message; six tests |
| `MQTT_App_PublishStatus()` | mqtt_app.c | Publish NORMAL or WARNING: Over-temperature; four tests |
| `vTaskNetworkInit()` | main.c | Initialize LwIP after scheduler start; task deletion check |
| `MX_LWIP_Init()` | LWIP/App/lwip.c | Start TCP/IP thread; initialization test |
| `TCPIP_Init_Done()` | lwip.c | Static IPv4, interface registration; success and failure tests |
| `ethernet_link_status_updated()` | lwip.c | Start MQTT only when interface/link up; gate test |
| `EthernetRxTask()` | LWIP/Target/ethernetif.c | Semaphore-driven RX and 100 ms link checks; two iteration tests |
| `HAL_ETH_RxCpltCallback()` | ethernetif.c | ISR-safe receive signal; valid handle and error guards |
| `ethernetif_init()` | ethernetif.c | Network driver registration; full source retained, mocked in selected tests |
| `ethernetif_input()` | ethernetif.c | Read and submit incoming Ethernet frames; full source retained, mocked in selected tests |
| `ethernet_link_check_state()` | ethernetif.c | PHY link status and MAC enable/disable; full source retained, mocked in selected tests |

The first 16 functions above are exercised by the new host suite (including static callbacks through their captured function pointers or host wrappers). The last three and lower-level Ethernet/PHY/OS/HAL routines are included in the full source but not individually unit tested by this suite. `main()` and generated peripheral initialization functions are also present in the project. No unsupported motor actuation functionality is counted.

## Source and test locations
- `snapshot/temperature_tasks.c` — exact bodies of six original functions plus network initialization.
- `snapshot/mqtt_app.c` and `.h` — final original application implementation.
- `snapshot/network_tasks.c` — exact bodies of five network integration functions.
- `src/firmware_under_test.c` — host-only wrapper; `src/firmware_under_test.h` — dependency interface; `src/lwip/` — host shim headers.
- `test/test_firmware_under_test.c` — 40 Unity test cases with hand-written dependency fakes; test names identify each function and scenario.
- `project.yml` — independent Ceedling configuration (not run during packaging).
- `run_host_tests.py` — executed standalone Unity runner.
