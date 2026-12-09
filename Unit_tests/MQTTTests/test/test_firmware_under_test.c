#include "unity.h"
#include "firmware_under_test.h"
#include <setjmp.h>
#include <string.h>
#include <stdio.h>
/* Hand-written host fakes. No real scheduler, Ethernet or broker is started. */
static mqtt_client_t client;
static mqtt_connection_cb_t conn_cb;
static void (*tcpip_cb)(void *);
static netif_status_callback_fn link_cb;
static jmp_buf loop_exit;
static int allocation_ok, connected, new_calls, connect_calls, free_calls, lock_depth, lock_calls, unlock_calls;
static err_t connect_result, publish_result;
static int pub_calls; static char topics[8][40], payloads[8][128];
static u16_t broker_port, keep_alive; static ip_addr_t broker_addr; static char client_id[64];
static int timer_calls, adc_calls, read_calls, notify_calls, yield_value, deleted, fatal, uart_calls;
static HAL_StatusTypeDef timer_result,adc_result,uart_result;
static uint32_t raw,notified; static eNotifyAction notify_action;
static int loop_calls,queue_result,queue_sends; static float sent,receive_temp;
static int tcpip_calls,netif_ok,default_calls,link_checks,rx_calls,sem_gives; static TickType_t ticks,sem_wait;
static int note_available;
void setUp(void){
 fixture_reset_source(); conn_cb=NULL;tcpip_cb=NULL;link_cb=NULL;
 allocation_ok=1; connected=1; new_calls=connect_calls=free_calls=lock_depth=lock_calls=unlock_calls=0;
 connect_result=publish_result=ERR_OK;pub_calls=0;memset(topics,0,sizeof topics);memset(payloads,0,sizeof payloads);
 timer_calls=adc_calls=read_calls=notify_calls=yield_value=deleted=fatal=uart_calls=0;
 timer_result=adc_result=uart_result=HAL_OK;raw=931;notified=0;loop_calls=queue_sends=0;queue_result=pdPASS;sent=0;receive_temp=25.03f;note_available=pdTRUE;
 tcpip_calls=default_calls=link_checks=rx_calls=sem_gives=0;netif_ok=1;ticks=0;sem_wait=0;
}
void tearDown(void){TEST_ASSERT_EQUAL_INT(0,lock_depth);}
mqtt_client_t *mqtt_client_new(void){new_calls++;return allocation_ok?&client:NULL;}
void mqtt_client_free(mqtt_client_t *c){TEST_ASSERT_TRUE(c==&client);free_calls++;}
err_t mqtt_client_connect(mqtt_client_t *c,const ip_addr_t *ip,u16_t port,mqtt_connection_cb_t cb,void *arg,const struct mqtt_connect_client_info_t *info){
 TEST_ASSERT_TRUE(c==&client);TEST_ASSERT_NULL(arg);connect_calls++;conn_cb=cb;broker_port=port;broker_addr=*ip;keep_alive=info->keep_alive;snprintf(client_id,sizeof client_id,"%s",info->client_id);return connect_result;
}
u8_t mqtt_client_is_connected(mqtt_client_t *c){TEST_ASSERT_TRUE(c==&client);return (u8_t)connected;}
err_t mqtt_publish(mqtt_client_t *c,const char *topic,const void *payload,u16_t len,u8_t qos,u8_t retain,mqtt_request_cb_t cb,void *arg){
 TEST_ASSERT_TRUE(c==&client);TEST_ASSERT_EQUAL_INT(1,lock_depth);TEST_ASSERT_EQUAL_UINT(0,qos);TEST_ASSERT_EQUAL_UINT(0,retain);TEST_ASSERT_NULL(cb);TEST_ASSERT_NULL(arg);TEST_ASSERT_TRUE(pub_calls<8);TEST_ASSERT_TRUE(len<128);snprintf(topics[pub_calls],40,"%s",topic);memcpy(payloads[pub_calls],payload,len);payloads[pub_calls][len]=0;pub_calls++;return publish_result;
}
void fake_lock(void){lock_calls++;lock_depth++;}void fake_unlock(void){unlock_calls++;lock_depth--;}
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *p){TEST_ASSERT_TRUE(p==&htim2);timer_calls++;return timer_result;}
HAL_StatusTypeDef HAL_ADC_Start_IT(ADC_HandleTypeDef *p){TEST_ASSERT_TRUE(p==&hadc1);adc_calls++;return adc_result;}
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *p){TEST_ASSERT_TRUE(p==&hadc1);read_calls++;return raw;}
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *p,uint8_t *b,uint16_t len,uint32_t timeout){TEST_ASSERT_TRUE(p==&huart2);TEST_ASSERT_NOT_NULL(b);TEST_ASSERT_TRUE(len>0);TEST_ASSERT_EQUAL_UINT(200,timeout);uart_calls++;return uart_result;}
void Error_Handler(void){fatal++;}void vTaskDelete(TaskHandle_t h){TEST_ASSERT_NULL(h);deleted++;}
BaseType_t xTaskNotifyFromISR(TaskHandle_t h,uint32_t value,eNotifyAction a,BaseType_t *wake){TEST_ASSERT_TRUE(h==xTempReadTaskHandle);notify_calls++;notified=value;notify_action=a;*wake=pdTRUE;return pdPASS;}
void fake_yield(BaseType_t x){yield_value=x;}
BaseType_t xTaskNotifyWait(uint32_t a,uint32_t b,uint32_t *out,TickType_t wait){TEST_ASSERT_EQUAL_UINT(0,a);TEST_ASSERT_EQUAL_UINT(0,b);TEST_ASSERT_EQUAL_UINT32(portMAX_DELAY,wait);if(loop_calls++)longjmp(loop_exit,1);*out=raw;return note_available;}
BaseType_t xQueueSend(QueueHandle_t q,const void *p,TickType_t wait){TEST_ASSERT_TRUE(q==xTempQueue);TEST_ASSERT_EQUAL_UINT(0,wait);queue_sends++;sent=*(const float*)p;return queue_result;}
BaseType_t xQueueReceive(QueueHandle_t q,void *p,TickType_t wait){TEST_ASSERT_TRUE(q==xTempQueue);TEST_ASSERT_EQUAL_UINT32(portMAX_DELAY,wait);if(loop_calls++)longjmp(loop_exit,1);*(float*)p=receive_temp;return queue_result;}
TickType_t xTaskGetTickCount(void){return ticks;}
BaseType_t xSemaphoreTake(SemaphoreHandle_t s,TickType_t wait){TEST_ASSERT_NOT_NULL(s);sem_wait=wait;if(loop_calls++)longjmp(loop_exit,1);ticks+=100;return pdTRUE;}
BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t s,BaseType_t *wake){TEST_ASSERT_NOT_NULL(s);sem_gives++;*wake=pdTRUE;return pdTRUE;}
void tcpip_init(void(*fn)(void*),void *arg){TEST_ASSERT_NULL(arg);tcpip_calls++;tcpip_cb=fn;}
struct netif *netif_add(struct netif *n,const ip4_addr_t *ip,const ip4_addr_t *mask,const ip4_addr_t *gateway,void *state,netif_init_fn init,netif_input_fn input){TEST_ASSERT_TRUE(n==&gnetif);TEST_ASSERT_EQUAL_UINT(192,ip->bytes[0]);TEST_ASSERT_EQUAL_UINT(168,ip->bytes[1]);TEST_ASSERT_EQUAL_UINT(100,ip->bytes[2]);TEST_ASSERT_EQUAL_UINT(2,ip->bytes[3]);TEST_ASSERT_EQUAL_UINT(255,mask->bytes[0]);TEST_ASSERT_EQUAL_UINT(0,mask->bytes[3]);TEST_ASSERT_EQUAL_UINT(0,gateway->bytes[3]);TEST_ASSERT_NULL(state);TEST_ASSERT_TRUE(init==ethernetif_init);TEST_ASSERT_TRUE(input==tcpip_input);return netif_ok?n:NULL;}
void netif_set_default(struct netif *n){TEST_ASSERT_TRUE(n==&gnetif);default_calls++;}
void netif_set_link_callback(struct netif *n,netif_status_callback_fn fn){TEST_ASSERT_TRUE(n==&gnetif);link_cb=fn;}
void netif_set_up(struct netif *n){n->up=1;}int netif_is_up(struct netif *n){return n->up;}int netif_is_link_up(struct netif *n){return n->link;}
err_t ethernetif_init(struct netif *n){(void)n;return ERR_OK;}err_t tcpip_input(void *p,struct netif *n){(void)p;(void)n;return ERR_OK;}
void ethernet_link_check_state(struct netif *n){(void)n;TEST_ASSERT_EQUAL_INT(1,lock_depth);link_checks++;}void ethernetif_input(struct netif *n){(void)n;TEST_ASSERT_EQUAL_INT(1,lock_depth);rx_calls++;}
static void establish(void){MQTT_App_Init();TEST_ASSERT_NOT_NULL(conn_cb);conn_cb(&client,NULL,MQTT_CONNECT_ACCEPTED);}
static void process_one(float t){receive_temp=t;loop_calls=0;if(setjmp(loop_exit)==0)vTaskProcessTemperature(NULL);}
static void read_one(void){loop_calls=0;if(setjmp(loop_exit)==0)vTaskReadTemperature(NULL);}
static void rx_one(void){loop_calls=0;if(setjmp(loop_exit)==0)fixture_run_eth_rx(&gnetif);}
void test_init_broker_configuration(void){MQTT_App_Init();TEST_ASSERT_EQUAL_INT(1,new_calls);TEST_ASSERT_EQUAL_INT(1,connect_calls);TEST_ASSERT_EQUAL_UINT(1883,broker_port);TEST_ASSERT_EQUAL_UINT(60,keep_alive);TEST_ASSERT_EQUAL_STRING("STM32_Motor_Monitor",client_id);uint8_t expected[]={192,168,100,1};TEST_ASSERT_EQUAL_UINT8_ARRAY(expected,broker_addr.bytes,4);TEST_ASSERT_EQUAL_INT(ERR_OK,mqttConnectError);}
void test_init_allocation_failure(void){allocation_ok=0;MQTT_App_Init();TEST_ASSERT_EQUAL_UINT32(1,mqttAllocationErrors);TEST_ASSERT_EQUAL_INT(0,connect_calls);}
void test_init_connect_failure_allows_retry(void){connect_result=ERR_CONN;MQTT_App_Init();TEST_ASSERT_EQUAL_INT(1,free_calls);TEST_ASSERT_EQUAL_INT(ERR_CONN,mqttConnectError);connect_result=ERR_OK;MQTT_App_Init();TEST_ASSERT_EQUAL_INT(2,new_calls);}
void test_init_duplicate_ignored(void){MQTT_App_Init();MQTT_App_Init();TEST_ASSERT_EQUAL_INT(1,connect_calls);TEST_ASSERT_EQUAL_UINT32(2,mqttInitCount);}
void test_connection_callback_accept_and_disconnect(void){establish();TEST_ASSERT_EQUAL_UINT(1,mqttConnected);conn_cb(&client,NULL,MQTT_CONNECT_DISCONNECTED);TEST_ASSERT_EQUAL_UINT(0,mqttConnected);TEST_ASSERT_EQUAL_INT(MQTT_CONNECT_DISCONNECTED,mqttConnectionStatus);}
void test_connection_callback_refusal(void){MQTT_App_Init();conn_cb(&client,NULL,MQTT_CONNECT_REFUSED_SERVER);TEST_ASSERT_EQUAL_UINT(0,mqttConnected);TEST_ASSERT_EQUAL_INT(MQTT_CONNECT_REFUSED_SERVER,mqttConnectionStatus);}
void test_temperature_publish_format_and_topic(void){establish();MQTT_App_PublishTemperature(25.03f);TEST_ASSERT_EQUAL_INT(1,pub_calls);TEST_ASSERT_EQUAL_STRING("motor/temperature",topics[0]);TEST_ASSERT_EQUAL_STRING("25.03",payloads[0]);TEST_ASSERT_EQUAL_UINT32(1,mqttPublishAccepted);}
void test_temperature_negative(void){establish();MQTT_App_PublishTemperature(-0.04f);TEST_ASSERT_EQUAL_STRING("-0.04",payloads[0]);}
void test_temperature_disconnected_skips(void){MQTT_App_PublishTemperature(25.03f);TEST_ASSERT_EQUAL_UINT32(1,mqttPublishSkipped);TEST_ASSERT_EQUAL_INT(0,pub_calls);TEST_ASSERT_EQUAL_INT(0,lock_calls);}
void test_temperature_stale_connection_skips_unlocks(void){establish();connected=0;MQTT_App_PublishTemperature(25);TEST_ASSERT_EQUAL_UINT32(1,mqttPublishSkipped);TEST_ASSERT_EQUAL_INT(1,unlock_calls);TEST_ASSERT_EQUAL_INT(0,pub_calls);}
void test_temperature_publish_error(void){establish();publish_result=ERR_MEM;MQTT_App_PublishTemperature(25);TEST_ASSERT_EQUAL_UINT32(1,mqttPublishErrors);TEST_ASSERT_EQUAL_INT(ERR_MEM,mqttPublishLastError);}
void test_temperature_oversized_payload(void){establish();MQTT_App_PublishTemperature(3.4e38f);TEST_ASSERT_EQUAL_UINT32(1,mqttPublishErrors);TEST_ASSERT_EQUAL_INT(ERR_VAL,mqttPublishLastError);TEST_ASSERT_EQUAL_INT(0,pub_calls);}
void test_status_normal_and_warning(void){establish();MQTT_App_PublishStatus(0);MQTT_App_PublishStatus(1);TEST_ASSERT_EQUAL_STRING("motor/status",topics[0]);TEST_ASSERT_EQUAL_STRING("NORMAL",payloads[0]);TEST_ASSERT_EQUAL_STRING("WARNING: Over-temperature",payloads[1]);TEST_ASSERT_EQUAL_UINT32(2,mqttPublishAccepted);}
void test_status_disconnected_skips(void){MQTT_App_PublishStatus(1);TEST_ASSERT_EQUAL_UINT32(1,mqttPublishSkipped);TEST_ASSERT_EQUAL_INT(0,pub_calls);}
void test_status_stale_connection(void){establish();connected=0;MQTT_App_PublishStatus(1);TEST_ASSERT_EQUAL_UINT32(1,mqttPublishSkipped);TEST_ASSERT_EQUAL_INT(1,unlock_calls);}
void test_status_publish_failure(void){establish();publish_result=ERR_MEM;MQTT_App_PublishStatus(1);TEST_ASSERT_EQUAL_UINT32(1,mqttPublishErrors);TEST_ASSERT_EQUAL_INT(ERR_MEM,mqttPublishLastError);}
void test_timer_start_and_delete(void){vTaskStartTime(NULL);TEST_ASSERT_EQUAL_INT(1,timer_calls);TEST_ASSERT_EQUAL_INT(1,deleted);TEST_ASSERT_EQUAL_INT(0,fatal);}
void test_timer_start_failure_calls_error_handler(void){timer_result=HAL_ERROR;vTaskStartTime(NULL);TEST_ASSERT_EQUAL_INT(1,fatal);}
void test_timer_callback_starts_adc(void){HAL_TIM_PeriodElapsedCallback(&htim2);TEST_ASSERT_EQUAL_INT(1,adc_calls);}
void test_timer_callback_ignores_other_timer(void){TIM_HandleTypeDef other={3};HAL_TIM_PeriodElapsedCallback(&other);TEST_ASSERT_EQUAL_INT(0,adc_calls);}
void test_timer_callback_adc_failure_counted(void){adc_result=HAL_ERROR;HAL_TIM_PeriodElapsedCallback(&htim2);TEST_ASSERT_EQUAL_UINT32(1,ulADCStartErrors);}
void test_adc_callback_notifies_raw_and_yields(void){HAL_ADC_ConvCpltCallback(&hadc1);TEST_ASSERT_EQUAL_INT(1,read_calls);TEST_ASSERT_EQUAL_INT(1,notify_calls);TEST_ASSERT_EQUAL_UINT32(931,notified);TEST_ASSERT_EQUAL_INT(eSetValueWithOverwrite,notify_action);TEST_ASSERT_EQUAL_INT(pdTRUE,yield_value);}
void test_adc_callback_ignores_other_adc(void){ADC_HandleTypeDef other={2};HAL_ADC_ConvCpltCallback(&other);TEST_ASSERT_EQUAL_INT(0,read_calls);TEST_ASSERT_EQUAL_INT(0,notify_calls);}
void test_adc_callback_null_task(void){xTempReadTaskHandle=NULL;HAL_ADC_ConvCpltCallback(&hadc1);TEST_ASSERT_EQUAL_INT(0,notify_calls);}
void test_conversion_all_4096_inputs(void){for(uint32_t i=0;i<4096;i++){float expected=(float)i*330.0f/4095.0f-50.0f;TEST_ASSERT_FLOAT_WITHIN(0.001f,expected,ADC_To_Temperature(i));}}
void test_acquisition_sends_converted_sample(void){read_one();TEST_ASSERT_EQUAL_INT(1,queue_sends);TEST_ASSERT_FLOAT_WITHIN(0.01f,25.03f,sent);TEST_ASSERT_EQUAL_UINT32(0,ulDroppedSamples);}
void test_acquisition_full_queue_increments_drop(void){queue_result=pdFALSE;read_one();TEST_ASSERT_EQUAL_UINT32(1,ulDroppedSamples);}
void test_acquisition_no_notification(void){note_available=pdFALSE;read_one();TEST_ASSERT_EQUAL_INT(0,queue_sends);}
void test_processing_normal_and_exact_threshold(void){establish();process_one(30.0f);TEST_ASSERT_EQUAL_STRING("30.00",payloads[0]);TEST_ASSERT_EQUAL_STRING("NORMAL",payloads[1]);TEST_ASSERT_EQUAL_INT(3,uart_calls);}
void test_processing_over_threshold(void){establish();process_one(30.02f);TEST_ASSERT_EQUAL_STRING("30.02",payloads[0]);TEST_ASSERT_EQUAL_STRING("WARNING: Over-temperature",payloads[1]);TEST_ASSERT_EQUAL_INT(4,uart_calls);}
void test_processing_no_queue_item(void){establish();queue_result=pdFALSE;process_one(25.03f);TEST_ASSERT_EQUAL_INT(0,pub_calls);}
void test_processing_uart_failure_still_publishes(void){establish();uart_result=HAL_ERROR;process_one(25.03f);TEST_ASSERT_EQUAL_UINT32(3,ulUARTTransmitErrors);TEST_ASSERT_EQUAL_INT(2,pub_calls);}
void test_network_init_starts_lwip_and_deletes(void){fixture_run_network_init();TEST_ASSERT_EQUAL_INT(1,tcpip_calls);TEST_ASSERT_EQUAL_INT(1,deleted);TEST_ASSERT_NOT_NULL(tcpip_cb);}
void test_lwip_initialization_configures_static_interface(void){MX_LWIP_Init();TEST_ASSERT_NOT_NULL(tcpip_cb);tcpip_cb(NULL);TEST_ASSERT_EQUAL_INT(1,default_calls);TEST_ASSERT_EQUAL_INT(1,gnetif.up);TEST_ASSERT_NOT_NULL(link_cb);TEST_ASSERT_EQUAL_INT(0,connect_calls);}
void test_lwip_add_failure(void){netif_ok=0;MX_LWIP_Init();tcpip_cb(NULL);TEST_ASSERT_EQUAL_INT(0,default_calls);TEST_ASSERT_NULL(link_cb);}
void test_link_callback_only_inits_mqtt_when_both_up(void){MX_LWIP_Init();tcpip_cb(NULL);gnetif.up=0;gnetif.link=1;link_cb(&gnetif);TEST_ASSERT_EQUAL_INT(0,connect_calls);gnetif.up=1;gnetif.link=0;link_cb(&gnetif);TEST_ASSERT_EQUAL_INT(0,connect_calls);gnetif.link=1;link_cb(&gnetif);TEST_ASSERT_EQUAL_INT(1,connect_calls);}
void test_ethernet_rx_callback_signals_semaphore(void){HAL_ETH_RxCpltCallback(&heth);TEST_ASSERT_EQUAL_INT(1,sem_gives);TEST_ASSERT_EQUAL_INT(pdTRUE,yield_value);}
void test_ethernet_rx_callback_ignores_wrong_handle_and_null_semaphore(void){ETH_HandleTypeDef other;HAL_ETH_RxCpltCallback(&other);fixture_set_eth_semaphore(NULL);HAL_ETH_RxCpltCallback(&heth);TEST_ASSERT_EQUAL_INT(0,sem_gives);}
void test_ethernet_rx_task_checks_link_and_processes_input(void){gnetif.link=1;rx_one();TEST_ASSERT_EQUAL_UINT32(100,sem_wait);TEST_ASSERT_EQUAL_INT(1,link_checks);TEST_ASSERT_EQUAL_INT(1,rx_calls);}
void test_ethernet_rx_task_link_down_skips_input(void){gnetif.link=0;rx_one();TEST_ASSERT_EQUAL_INT(1,link_checks);TEST_ASSERT_EQUAL_INT(0,rx_calls);}
