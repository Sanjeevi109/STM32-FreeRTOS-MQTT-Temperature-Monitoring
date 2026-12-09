# Build and demonstrate the final MQTT application

## Prerequisites
STM32CubeIDE and STM32F4 support for rebuilding; Renode 1.17.1 (Windows), OpenVPN TAP adapter, Mosquitto and Python/GCC for host tests. The saved project includes the FreeRTOS and LwIP sources. The original Windows paths in `Setup/Manual_Commands.txt` reflect the previous local installation. Change paths to the actual checkout and retain the same IP configuration. No UART analyzer is needed for the MQTT demo.

## Firmware
Import `Firmware/RTOS_temp` as an existing project. Rebuild to produce `Firmware/RTOS_temp/Debug/RTOS_temp.elf`; alternatively use the preserved `evidence/build/RTOS_temp.elf` for the recovered firmware. Original build intermediates are intentionally excluded. Do not regenerate the `.ioc` without protecting manually integrated FreeRTOS/LwIP source.

## TAP (Administrator CMD)
```cmd
ipconfig
netsh interface ipv4 set address name="renode-tap" static 192.168.100.1 255.255.255.0
```
Only run the static-IP command if required. If TAP is missing, use the earlier TAP creation instructions in `Setup/Manual_Commands.txt` with OpenVPN installed. Use `renode-tap`, not the unrelated adapters.

## Renode (Administrator)
Example checkout: `C:/GitHub/Temperature_MQTT`. Substitute your path.
```text
mach create "STM32_test"
machine LoadPlatformDescription @C:/GitHub/Temperature_MQTT/Firmware/RTOS_temp/Renode/stm32f407_custom.repl
sysbus LoadELF @C:/GitHub/Temperature_MQTT/evidence/build/RTOS_temp.elf
emulation CreateTap "renode-tap" "tap"
emulation CreateSwitch "switch"
connector Connect host.tap switch
connector Connect sysbus.ethernet switch
```
Verify TAP has 192.168.100.1 after Renode opens it. Then start the broker before starting emulation.

## Broker — CMD 1 (Administrator)
```cmd
net stop mosquitto
cd /d "C:\Program Files\mosquitto"
mosquitto.exe -c "C:\GitHub\Temperature_MQTT\Setup\mosquitto_test.conf" -v
```
The minimal recreated configuration binds to TAP and permits anonymous local demonstration only. Do not expose this broker to an untrusted network. Keep the terminal open. If the service is already stopped, continue.

## Subscriber — CMD 2
```cmd
cd /d "C:\Program Files\mosquitto"
mosquitto_sub.exe -h 192.168.100.1 -p 1883 -t "motor/#" -v
```

## Start and inject samples — Renode
```text
start
sysbus.adc1 FeedSample 931 8 5
```
Check the broker for the STM32 client connection and PUBLISH lines. Verify the subscriber reports `motor/temperature 25.03` and `motor/status NORMAL`. Then inject one set at a time, allowing the preceding set to be consumed:
```text
sysbus.adc1 FeedSample 1117 8 5
sysbus.adc1 FeedSample 993 8 5
sysbus.adc1 FeedSample 992 8 5
```
Expected: 40.01 WARNING, 30.02 WARNING, 29.94 NORMAL. Warning payload is `WARNING: Over-temperature`. The final number is repeat count, not a delay. Empty sample queue can yield -50.00; this is a current simulation limitation. Avoid long pauses (MQTT keep-alive is 60 s); if connection is lost and publishing does not recover, restart the demonstration from a fresh Renode instance with the broker/subscriber ready. `Clear` is case-sensitive and removes the virtual machine/network; recreate as needed.
