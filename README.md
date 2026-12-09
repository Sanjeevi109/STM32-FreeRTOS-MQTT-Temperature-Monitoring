# RTOS-based temperature monitoring with MQTT
**Sanjeevi Neethirajan | STM32F407VG | FreeRTOS | LwIP | Renode | Mosquitto**

This repository contains the final simulation-based temperature monitoring firmware. A timer initiates a 12-bit ADC conversion; interrupt-safe notifications, FreeRTOS tasks and a bounded queue transfer the sample for conversion and threshold evaluation. The supervisor receives the temperature and status through MQTT. UART is diagnostic only. Motor control and automatic shutdown are outside the final scope.

## Repository contents

| Path | Contents |
|---|---|
| `Firmware/RTOS_temp/` | Original final STM32CubeIDE project, Core, Drivers, FreeRTOS, LwIP port, Middlewares, LWIP, Renode platform, `.ioc`, project files and linker scripts |
| `Unit_tests/TemperatureTests/` | Recovered historical Ceedling/CMock test project (pre-MQTT); unchanged |
| `Unit_tests/MQTTTests/` | New Unity tests against final application source, extracted function bodies, host shims, Ceedling configuration and independent test runner |
| `docs/Architecture.md` | Updated firmware and network architecture, data flow |
| `docs/STM32_Configuration.md` | Final peripheral, clock, interrupt, RTOS and LwIP configuration |
| `docs/Testing.md` | Actual host test results, integration evidence, requirement mapping and limitations |
| `docs/Functions.md` | Functions and corresponding tests |
| `docs/Setup.md`, `Setup/` | Build/demo instructions, broker configuration and monitor commands |
| `evidence/` | Original pre-MQTT evidence, final MQTT screenshots/logs, preserved ELF and new host test output |
| `docs/previous_submission/` | Original ELN0006 technical report, verification and setup PDFs, retained for historical reference |

## Build and demonstration
Import `Firmware/RTOS_temp` as an existing STM32CubeIDE project. See [Setup](docs/Setup.md) for the Windows TAP configuration, Renode platform, broker and subscriber. The preserved ELF is at `evidence/build/RTOS_temp.elf` (not rebuilt for this package). Rebuild locally to generate a new `Debug/RTOS_temp.elf`. The `.ioc` is not the sole source of truth: several RTOS and LwIP integration changes were made in source code. Do not regenerate CubeMX blindly.

## Test execution
The original `TemperatureTests` project is retained as historical coverage. The new suite includes the exact final MQTT implementation and extracted final application functions, with hand-written host fakes rather than generated CMock mocks. It was compiled and executed with GCC and Unity in the packaging environment: **40 tests, 0 failures, 0 ignored**. See [Testing](docs/Testing.md) and `evidence/Unit_Test_Results/MQTT_Host_Test_Results.txt`.

Optional reproducibility commands (from the repository root):
```sh
cd Unit_tests/MQTTTests
python run_host_tests.py
```
Python 3 and GCC are required. A separate Ceedling `project.yml` is provided for use with the existing Ceedling installation; Ceedling itself was not available to run here. The original test project was not rerun.

## Current validation boundary
The prior Renode demonstration verified end-to-end MQTT temperature and status, including threshold boundaries and return to NORMAL. Host unit tests do not simulate the scheduler or network stack. Physical hardware, real-time latency, dedicated B1/B5 integration measurements, invalid-input detection and automatic MQTT reconnection remain unverified or incomplete. A successful QoS 0 publish request is not a delivery guarantee. See `docs/Testing.md`.

## GitHub update
Merge these folders into the existing repository, reviewing changes before committing. Preserve prior evidence and history. The final firmware source is recovered from `ELN0006_Final_Project_Submission.zip`; build intermediates and backup directories are excluded. The original ELF is retained separately. No remote repository was changed by packaging.
