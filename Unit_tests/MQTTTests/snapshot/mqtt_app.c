#include "mqtt_app.h"
#include "lwip/apps/mqtt.h"
#include "lwip/ip_addr.h"
#include "lwip/tcpip.h"
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* MQTT configuration */
#define MQTT_BROKER_PORT    1883
#define MQTT_KEEP_ALIVE     60
#define MQTT_CLIENT_ID      "STM32_Motor_Monitor"
#define MQTT_TEMP_TOPIC     "motor/temperature"
#define MQTT_STATUS_TOPIC   "motor/status"

/* MQTT client variables */
static mqtt_client_t *mqttClient = NULL;
static ip_addr_t brokerIP;

/* Diagnostic variables */
volatile uint8_t mqttConnected = 0;
volatile int mqttConnectionStatus = -1;
volatile int mqttConnectError = -999;
volatile uint32_t mqttAllocationErrors = 0;
volatile uint32_t mqttInitCount = 0;
volatile uint32_t mqttPublishAccepted = 0;
volatile uint32_t mqttPublishErrors = 0;
volatile uint32_t mqttPublishSkipped = 0;
volatile int mqttPublishLastError = 0;


/* =========================================================
 * MQTT CONNECTION CALLBACK
 * ========================================================= */

static void MQTT_ConnectionCallback(
    mqtt_client_t *client,
    void *arg,
    mqtt_connection_status_t status)
{
    (void)client;
    (void)arg;

    mqttConnectionStatus = (int)status;

    if (status == MQTT_CONNECT_ACCEPTED)
    {
        mqttConnected = 1;
    }
    else
    {
        mqttConnected = 0;
    }
}


/* =========================================================
 * MQTT APPLICATION INITIALIZATION
 * Must be called in TCP/IP thread context
 * or with the core lock held.
 * ========================================================= */

void MQTT_App_Init(void)
{
    err_t result;

    mqttInitCount++;

    struct mqtt_connect_client_info_t clientInfo = {0};

    /* Prevent duplicate initialization */
    if (mqttClient != NULL)
    {
        return;
    }

    /* Create MQTT client */
    mqttClient = mqtt_client_new();

    if (mqttClient == NULL)
    {
        mqttAllocationErrors++;
        return;
    }

    /* Configure broker IP address */
    IP_ADDR4(&brokerIP, 192, 168, 100, 1);

    /* Configure MQTT client information */
    clientInfo.client_id = MQTT_CLIENT_ID;
    clientInfo.keep_alive = MQTT_KEEP_ALIVE;

    /* Initiate MQTT connection */
    result = mqtt_client_connect(
        mqttClient,
        &brokerIP,
        MQTT_BROKER_PORT,
        MQTT_ConnectionCallback,
        NULL,
        &clientInfo
    );

    mqttConnectError = (int)result;

    if (result != ERR_OK)
    {
        mqttConnected = 0;

        mqtt_client_free(mqttClient);
        mqttClient = NULL;
    }
}


/* =========================================================
 * MQTT TEMPERATURE PUBLISHING
 * Called by the temperature processing task.
 * Must not be called from an ISR.
 * QoS 0: ERR_OK means the request was accepted,
 * not that delivery was confirmed.
 * ========================================================= */

void MQTT_App_PublishTemperature(float temperature)
{
    char payload[32];
    int length;
    err_t result;

    /* Check MQTT connection */
    if (!mqttConnected)
    {
        mqttPublishSkipped++;
        return;
    }

    /* Convert temperature into a string */
    length = snprintf(
        payload,
        sizeof(payload),
        "%.2f",
        (double)temperature
    );

    /* Validate payload length */
    if ((length <= 0) ||
        ((size_t)length >= sizeof(payload)))
    {
        mqttPublishLastError = ERR_VAL;
        mqttPublishErrors++;
        return;
    }

    /* Protect LwIP core */
    LOCK_TCPIP_CORE();

    if ((mqttClient == NULL) ||
        !mqtt_client_is_connected(mqttClient))
    {
        mqttPublishSkipped++;

        UNLOCK_TCPIP_CORE();
        return;
    }

    /* Publish temperature */
    result = mqtt_publish(
        mqttClient,
        MQTT_TEMP_TOPIC,
        payload,
        (u16_t)length,
        0,
        0,
        NULL,
        NULL
    );

    /* Release LwIP core */
    UNLOCK_TCPIP_CORE();

    mqttPublishLastError = (int)result;

    /* Update diagnostic counters */
    if (result == ERR_OK)
    {
        mqttPublishAccepted++;
    }
    else
    {
        mqttPublishErrors++;
    }
}


/* =========================================================
 * MQTT TEMPERATURE STATUS PUBLISHING
 * 0 = NORMAL
 * 1 = OVER-TEMPERATURE WARNING
 * Called from the temperature processing task.
 * Must not be called from an ISR or with core lock held.
 * ========================================================= */

void MQTT_App_PublishStatus(uint8_t overTemperature)
{
    const char *payload;
    err_t result;

    /* Check MQTT connection */
    if (!mqttConnected)
    {
        mqttPublishSkipped++;
        return;
    }

    /* Select temperature status */
    if (overTemperature)
    {
        payload = "WARNING: Over-temperature";
    }
    else
    {
        payload = "NORMAL";
    }

    /* Protect LwIP core */
    LOCK_TCPIP_CORE();

    /* Verify MQTT client connection */
    if ((mqttClient == NULL) ||
        !mqtt_client_is_connected(mqttClient))
    {
        mqttPublishSkipped++;

        UNLOCK_TCPIP_CORE();
        return;
    }

    /* Publish temperature status */
    result = mqtt_publish(
        mqttClient,
        MQTT_STATUS_TOPIC,
        payload,
        (u16_t)strlen(payload),
        0,
        0,
        NULL,
        NULL
    );

    /* Release LwIP core */
    UNLOCK_TCPIP_CORE();

    mqttPublishLastError = (int)result;

    /* Update diagnostic counters */
    if (result == ERR_OK)
    {
        mqttPublishAccepted++;
    }
    else
    {
        mqttPublishErrors++;
    }
}
