/* Extracted function bodies from LWIP/App/lwip.c and LWIP/Target/ethernetif.c. */

static void ethernet_link_status_updated(struct netif *netif)
{
    if (netif_is_up(netif) && netif_is_link_up(netif))
    {
        /* USER CODE BEGIN 5 */

        MQTT_App_Init();

        /* USER CODE END 5 */
    }
    else
    {
        /* USER CODE BEGIN 6 */

        /* USER CODE END 6 */
    }
}

static void TCPIP_Init_Done(void *arg)
{
    (void)arg;

    IP4_ADDR(&ipaddr, 192, 168, 100, 2);
    IP4_ADDR(&netmask, 255, 255, 255, 0);
    IP4_ADDR(&gw, 0, 0, 0, 0);

    if (netif_add(&gnetif, &ipaddr, &netmask, &gw,
                  NULL, &ethernetif_init,
                  &tcpip_input) == NULL)
    {
        return;
    }

    netif_set_default(&gnetif);

    netif_set_link_callback(&gnetif,
                            ethernet_link_status_updated);

    netif_set_up(&gnetif);


}

void MX_LWIP_Init(void)
{
    tcpip_init(TCPIP_Init_Done, NULL);

    /* USER CODE BEGIN 3 */

    /* USER CODE END 3 */
}

static void EthernetRxTask(void *argument)
{
  struct netif *netif = (struct netif *)argument;
  TickType_t lastLinkCheck = xTaskGetTickCount();
  const TickType_t interval = pdMS_TO_TICKS(ETH_LINK_CHECK_MS);

  for (;;)
  {
    /* Normally awakened by the RX interrupt; timeout also checks the PHY. */
    (void)xSemaphoreTake(EthRxSemaphore, interval);
    LOCK_TCPIP_CORE();
    TickType_t now = xTaskGetTickCount();
    if ((TickType_t)(now - lastLinkCheck) >= interval)
    {
      ethernet_link_check_state(netif);
      lastLinkCheck = now;
    }
    if (netif_is_link_up(netif))
    {
      ethernetif_input(netif);
    }
    UNLOCK_TCPIP_CORE();
  }
}

void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *ethHandle)
{
  BaseType_t higherPriorityTaskWoken = pdFALSE;
  if ((ethHandle == &heth) && (EthRxSemaphore != NULL))
  {
    (void)xSemaphoreGiveFromISR(EthRxSemaphore, &higherPriorityTaskWoken);
    portYIELD_FROM_ISR(higherPriorityTaskWoken);
  }
}
