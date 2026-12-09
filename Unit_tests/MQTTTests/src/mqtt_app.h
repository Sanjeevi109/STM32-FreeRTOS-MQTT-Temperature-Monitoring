#ifndef MQTT_APP_H
#define MQTT_APP_H

#include <stdint.h>

extern volatile uint8_t mqttConnected;
extern volatile int mqttConnectionStatus;
extern volatile int mqttConnectError;
extern volatile uint32_t mqttAllocationErrors;
extern volatile uint32_t mqttInitCount;

extern volatile uint32_t mqttPublishAccepted;
extern volatile uint32_t mqttPublishErrors;
extern volatile uint32_t mqttPublishSkipped;
extern volatile int mqttPublishLastError;

void MQTT_App_Init(void);
void MQTT_App_PublishTemperature(float temperature);
void MQTT_App_PublishStatus(uint8_t overTemperature);

#endif
