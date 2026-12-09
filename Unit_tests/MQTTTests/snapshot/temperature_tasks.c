/* Extracted verbatim function bodies from Firmware/RTOS_temp/Core/Src/main.c. Host fixture provides globals and dependencies. */

static void vTaskNetworkInit(void *pvParameters)
{
    (void)pvParameters;

    MX_LWIP_Init();

    vTaskDelete(NULL);
}

void vTaskStartTime(void *pvParameters)
{
    (void)pvParameters;

    if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK)
    {
        Error_Handler();
    }

    /* Timer continues running after task deletion */
    vTaskDelete(NULL);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        if (HAL_ADC_Start_IT(&hadc1) != HAL_OK)
        {
            ulADCStartErrors++;
        }
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;

        uint32_t rawADC = HAL_ADC_GetValue(hadc);

        if (xTempReadTaskHandle != NULL)
        {
            xTaskNotifyFromISR(
                xTempReadTaskHandle,
                rawADC,
                eSetValueWithOverwrite,
                &xHigherPriorityTaskWoken
            );

            portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
        }
    }
}

float ADC_To_Temperature(uint32_t rawADC)
{
    float voltage;

    voltage = ((float)rawADC / ADC_MAX_VALUE)
              * ADC_REFERENCE_VOLTAGE;

    return (voltage - 0.5f) * 100.0f;
}

void vTaskReadTemperature(void *pvParameters)
{
    (void)pvParameters;

    uint32_t rawADC = 0;
    float temperatureC = 0.0f;

    for (;;)
    {
        if (xTaskNotifyWait(
                0,
                0,
                &rawADC,
                portMAX_DELAY
            ) == pdTRUE)
        {
            temperatureC = ADC_To_Temperature(rawADC);

            if (xQueueSend(
                    xTempQueue,
                    &temperatureC,
                    0
                ) != pdPASS)
            {
                ulDroppedSamples++;
            }
        }
    }
}

void vTaskProcessTemperature(void *pvParameters)
{
    (void)pvParameters;

    float receivedTemp = 0.0f;
    char buffer[128];

    const char warning[] =
        "WARNING: Over-temperature threshold exceeded!\r\n";

    for (;;)
    {
        if (xQueueReceive(
                xTempQueue,
                &receivedTemp,
                portMAX_DELAY
            ) == pdTRUE)
        {
        	int len = snprintf(
        	    buffer,
        	    sizeof(buffer),
        	    "Temperature: %.2f C\r\n",
        	    receivedTemp
        	);

            /* Validate formatted message length */
            if ((len > 0) &&
                ((size_t)len < sizeof(buffer)))
            {
                if (HAL_UART_Transmit(
                        &huart2,
                        (uint8_t *)buffer,
                        (uint16_t)len,
                        UART_TIMEOUT_MS
                    ) != HAL_OK)
                {
                    ulUARTTransmitErrors++;
                }
            }
            else
            {
                ulUARTTransmitErrors++;
            }


            len = snprintf(
                buffer,
                sizeof(buffer),
                "MQTT: Init=%lu Connected=%u Status=%d Error=%d AllocErrors=%lu\r\n",
                (unsigned long)mqttInitCount,
                (unsigned int)mqttConnected,
                mqttConnectionStatus,
                mqttConnectError,
                (unsigned long)mqttAllocationErrors
            );

            if ((len > 0) && ((size_t)len < sizeof(buffer)))
            {
                if (HAL_UART_Transmit(
                        &huart2,
                        (uint8_t *)buffer,
                        (uint16_t)len,
                        UART_TIMEOUT_MS
                    ) != HAL_OK)
                {
                    ulUARTTransmitErrors++;
                }
            }


            /* Check over-temperature condition */
            if (receivedTemp > TEMP_THRESHOLD_C)
            {
                if (HAL_UART_Transmit(
                        &huart2,
                        (uint8_t *)warning,
                        (uint16_t)(sizeof(warning) - 1U),
                        UART_TIMEOUT_MS
                    ) != HAL_OK)
                {
                    ulUARTTransmitErrors++;
                }
            }
            /* Send the actual processed sample to the MQTT broker. */
            MQTT_App_PublishTemperature(receivedTemp);

            if (receivedTemp > TEMP_THRESHOLD_C)
            {
                MQTT_App_PublishStatus(1);
            }
            else
            {
                MQTT_App_PublishStatus(0);
            }

            len = snprintf(buffer, sizeof(buffer),
                "MQTT PUB: Accepted=%lu Errors=%lu Skipped=%lu LastError=%d\r\n",
                (unsigned long)mqttPublishAccepted,
                (unsigned long)mqttPublishErrors,
                (unsigned long)mqttPublishSkipped,
                mqttPublishLastError);

            if ((len > 0) && ((size_t)len < sizeof(buffer)))
            {
                if (HAL_UART_Transmit(&huart2, (uint8_t *)buffer,
                                      (uint16_t)len, UART_TIMEOUT_MS) != HAL_OK)
                {
                    ulUARTTransmitErrors++;
                }
            }
            else
            {
                ulUARTTransmitErrors++;
            }
        }
    }
}
