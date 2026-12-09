/* Host-only adapter. The original firmware and function bodies are unchanged. */
#include "firmware_under_test.h"
#include <stdio.h>
#include <string.h>
#define TEMP_THRESHOLD_C 30.0f
#define ADC_REFERENCE_VOLTAGE 3.3f
#define ADC_MAX_VALUE 4095.0f
#define UART_TIMEOUT_MS 200U
#define ETH_LINK_CHECK_MS 100U
TIM_HandleTypeDef htim2={TIM2};
ADC_HandleTypeDef hadc1={ADC1};
UART_HandleTypeDef huart2;
ETH_HandleTypeDef heth;
TaskHandle_t xTempReadTaskHandle;
QueueHandle_t xTempQueue;
volatile uint32_t ulADCStartErrors,ulDroppedSamples,ulUARTTransmitErrors;
struct netif gnetif;
ip4_addr_t ipaddr,netmask,gw;
static SemaphoreHandle_t EthRxSemaphore;
#include "../snapshot/mqtt_app.c"
#include "../snapshot/temperature_tasks.c"
#include "../snapshot/network_tasks.c"
void fixture_reset_source(void) {
 mqttClient=NULL; memset(&brokerIP,0,sizeof brokerIP);
 mqttConnected=0; mqttConnectionStatus=-1; mqttConnectError=-999;
 mqttAllocationErrors=0; mqttInitCount=0; mqttPublishAccepted=0;
 mqttPublishErrors=0; mqttPublishSkipped=0; mqttPublishLastError=0;
 ulADCStartErrors=0; ulDroppedSamples=0; ulUARTTransmitErrors=0;
 xTempReadTaskHandle=(void*)1; xTempQueue=(void*)2; EthRxSemaphore=(void*)3;
 memset(&gnetif,0,sizeof gnetif);
}
void fixture_run_network_init(void){vTaskNetworkInit(NULL);}
void fixture_run_eth_rx(struct netif *n){EthernetRxTask(n);}
void fixture_set_eth_semaphore(SemaphoreHandle_t s){EthRxSemaphore=s;}
