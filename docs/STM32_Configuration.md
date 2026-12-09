# Final STM32 and network configuration

Configuration extracted from the recovered final `RTOS_temp.ioc`, `Core/Src/main.c`, `LWIP/Target/lwipopts.h`, `LWIP/Target/ethernetif.c`, `LWIP/App/lwip.c` and `third_party/FreeRTOS/include/FreeRTOSConfig.h`. Source settings take precedence over historical screenshots or generated comments.

| Component | Final setting |
|---|---|
| MCU | STM32F407VG, ARM Cortex-M4 |
| System clock / HCLK | 25 MHz configured |
| APB1 peripheral clock | 6.25 MHz |
| TIM2 clock | 12.5 MHz configured |
| TIM2 PSC / ARR | 12499 / 999 |
| Nominal sampling | 12.5 MHz / (12500 × 1000) = 1 Hz |
| ADC1 regular channel | 8 (PB0); previously 1 (PA1) |
| ADC resolution | 12 bits, single conversion, software start; 84-cycle sample time |
| ADC conversion model | 3.3 V reference, TMP36 model (500 mV offset, 10 mV/°C) |
| USART2 | 115200 baud, TX PD5; diagnostics only |
| Ethernet | RMII; final source starts interrupt-based reception |
| NVIC priority group | 4 preemption bits (NVIC_PRIORITYGROUP_4) |
| ADC IRQ priority | 5 |
| TIM2 IRQ priority | 6 |
| Ethernet IRQ priority | 6 |

The `.ioc` still labels ETH RxMode as polling; the actual `ethernetif.c` calls `HAL_ETH_Start_IT()` and uses an ISR-to-task semaphore. Preserve the manual changes when rebuilding. The Renode platform adds `Analog.STM32_ADC` at `0x40012000`, IRQ 18, to the STM32F4 Discovery virtual board. Renode peripheral model clock frequencies and physical board timing require separate verification.

## Native FreeRTOS
| Item | Setting |
|---|---|
| Tick rate | 1000 Hz |
| Preemption | Enabled |
| Kernel interrupt priority | 15 shifted left 4 |
| Maximum syscall interrupt priority | 5 shifted left 4 |
| Exception routing | `vPortSVCHandler` → `SVC_Handler`; `xPortPendSVHandler` → `PendSV_Handler` |
| Timer-start task | Priority 3; one-time |
| Temperature acquisition | Priority 2; waits on notification |
| Temperature processing | Priority 1; waits on queue |
| Network-init task | Priority 1; one-time |
| Ethernet RX task | Priority 2; stack 384 words |
| TCP/IP thread | Priority 2; configured stack 2048 |
| Temperature queue | 10 floats; send with zero wait; count rejected samples |

## LwIP and MQTT configuration
| Parameter | Final value |
|---|---|
| WITH_RTOS / NO_SYS | 1 / 0 |
| LWIP_DHCP | 0 (static IPv4) |
| LWIP_TCPIP_CORE_LOCKING | 1 |
| LWIP_NETIF_LINK_CALLBACK | 1 |
| LWIP_NETCONN / LWIP_SOCKET | 0 / 0 (raw MQTT API) |
| TCPIP mailbox size | 8 |
| STM32 IPv4 | 192.168.100.2 |
| TAP IPv4 | 192.168.100.1 |
| Netmask / STM32 gateway | 255.255.255.0 / 0.0.0.0 |
| Ethernet link check | 100 ms nominal |
| Broker | 192.168.100.1:1883 |
| MQTT client ID | STM32_Motor_Monitor |
| Keep alive | 60 s |
| Topic / payload | motor/temperature: two decimal float; motor/status: NORMAL or WARNING: Over-temperature |
| QoS / retain | 0 / 0 |

The original pre-MQTT CubeMX images are stored under `evidence/Pre_MQTT`; they are historical, not evidence of the final PB0/PD5 Ethernet-enabled configuration. The final `.ioc` and C files are the configuration record.
