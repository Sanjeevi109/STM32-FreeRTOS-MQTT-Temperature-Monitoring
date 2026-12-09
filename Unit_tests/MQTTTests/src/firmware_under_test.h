#ifndef FIRMWARE_UNDER_TEST_H
#define FIRMWARE_UNDER_TEST_H
#include <stdint.h>
#include <stddef.h>
#include "mqtt_app.h"
typedef uint16_t u16_t;
typedef uint8_t u8_t;
typedef int err_t;
enum {ERR_OK=0, ERR_MEM=-1, ERR_VAL=-6, ERR_CONN=-11};
typedef struct {uint8_t bytes[4];} ip_addr_t;
typedef ip_addr_t ip4_addr_t;
#define IP_ADDR4(p,a,b,c,d) (*(p)=(ip_addr_t){{a,b,c,d}})
#define IP4_ADDR IP_ADDR4
struct mqtt_client {int placeholder;};
typedef struct mqtt_client mqtt_client_t;
typedef enum {MQTT_CONNECT_ACCEPTED=0, MQTT_CONNECT_REFUSED_SERVER=3, MQTT_CONNECT_DISCONNECTED=256} mqtt_connection_status_t;
typedef void (*mqtt_connection_cb_t)(mqtt_client_t *,void *,mqtt_connection_status_t);
typedef void (*mqtt_request_cb_t)(void *,err_t);
struct mqtt_connect_client_info_t {const char *client_id; u16_t keep_alive;};
mqtt_client_t *mqtt_client_new(void);
void mqtt_client_free(mqtt_client_t *c);
err_t mqtt_client_connect(mqtt_client_t *,const ip_addr_t *,u16_t,mqtt_connection_cb_t,void *,const struct mqtt_connect_client_info_t *);
u8_t mqtt_client_is_connected(mqtt_client_t *);
err_t mqtt_publish(mqtt_client_t *,const char *,const void *,u16_t,u8_t,u8_t,mqtt_request_cb_t,void *);
void fake_lock(void); void fake_unlock(void);
#define LOCK_TCPIP_CORE() fake_lock()
#define UNLOCK_TCPIP_CORE() fake_unlock()
typedef enum {HAL_OK=0,HAL_ERROR=1} HAL_StatusTypeDef;
typedef struct {int Instance;} TIM_HandleTypeDef;
typedef struct {int Instance;} ADC_HandleTypeDef;
typedef struct {int unused;} UART_HandleTypeDef;
typedef struct {int unused;} ETH_HandleTypeDef;
#define TIM2 2
#define ADC1 1
extern TIM_HandleTypeDef htim2;
extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart2;
extern ETH_HandleTypeDef heth;
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *);
HAL_StatusTypeDef HAL_ADC_Start_IT(ADC_HandleTypeDef *);
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *,uint8_t *,uint16_t,uint32_t);
void Error_Handler(void);
typedef int BaseType_t;
typedef uint32_t TickType_t;
typedef void *TaskHandle_t;
typedef void *QueueHandle_t;
typedef void *SemaphoreHandle_t;
typedef enum {eSetValueWithOverwrite=3} eNotifyAction;
#define pdFALSE 0
#define pdTRUE 1
#define pdPASS 1
#define portMAX_DELAY UINT32_MAX
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
extern TaskHandle_t xTempReadTaskHandle;
extern QueueHandle_t xTempQueue;
extern volatile uint32_t ulADCStartErrors,ulDroppedSamples,ulUARTTransmitErrors;
void vTaskDelete(TaskHandle_t);
BaseType_t xTaskNotifyFromISR(TaskHandle_t,uint32_t,eNotifyAction,BaseType_t *);
BaseType_t xTaskNotifyWait(uint32_t,uint32_t,uint32_t *,TickType_t);
BaseType_t xQueueSend(QueueHandle_t,const void *,TickType_t);
BaseType_t xQueueReceive(QueueHandle_t,void *,TickType_t);
void fake_yield(BaseType_t);
#define portYIELD_FROM_ISR(x) fake_yield(x)
TickType_t xTaskGetTickCount(void);
BaseType_t xSemaphoreTake(SemaphoreHandle_t,TickType_t);
BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t,BaseType_t *);
struct netif {int up,link;};
typedef err_t (*netif_init_fn)(struct netif *);
typedef err_t (*netif_input_fn)(void *,struct netif *);
typedef void (*netif_status_callback_fn)(struct netif *);
extern struct netif gnetif;
extern ip4_addr_t ipaddr,netmask,gw;
void tcpip_init(void (*fn)(void *),void *arg);
struct netif *netif_add(struct netif *,const ip4_addr_t *,const ip4_addr_t *,const ip4_addr_t *,void *,netif_init_fn,netif_input_fn);
void netif_set_default(struct netif *);
void netif_set_link_callback(struct netif *,netif_status_callback_fn);
void netif_set_up(struct netif *);
int netif_is_up(struct netif *);
int netif_is_link_up(struct netif *);
err_t ethernetif_init(struct netif *);
err_t tcpip_input(void *,struct netif *);
void ethernet_link_check_state(struct netif *);
void ethernetif_input(struct netif *);
void vTaskStartTime(void *);
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *);
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *);
float ADC_To_Temperature(uint32_t);
void vTaskReadTemperature(void *);
void vTaskProcessTemperature(void *);
void MX_LWIP_Init(void);
void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *);
/* Host-only fixture accessors; not part of target firmware. */
void fixture_reset_source(void);
void fixture_run_network_init(void);
void fixture_run_eth_rx(struct netif *);
void fixture_set_eth_semaphore(SemaphoreHandle_t);
#endif
