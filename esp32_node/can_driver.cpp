#include <string.h>
#include "app_config.h"
#include "can_driver.h"

bool CanDriver_Init(void)
{
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(PIN_TWAI_TX, PIN_TWAI_RX, APP_TWAI_MODE);
    const twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
    const twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    esp_err_t e;
    bool ok = false;

    g.rx_queue_len = 20U;
    g.tx_queue_len = 5U;

    e = twai_driver_install(&g, &t, &f);
    if (e == ESP_OK)
    {
        e = twai_start();
        ok = (e == ESP_OK);
    }
    if (!ok)
    {
        Serial.print("TWAI init failed, code ");
        Serial.println((int)e);
    }
    return ok;
}

bool CanDriver_Send(uint32_t id, const uint8_t *data8)
{
    twai_message_t m;
    uint8_t i;

    (void)memset(&m, 0, sizeof(m));
    m.identifier       = id;
    m.data_length_code = (uint8_t)CAN_DLC_STD;
#if (APP_SELFTEST_MODE != 0)
    m.self = 1U;                      /* receive our own frame in self-test */
#endif
    for (i = 0U; i < CAN_DLC_STD; i++)
    {
        m.data[i] = data8[i];
    }
    return (twai_transmit(&m, pdMS_TO_TICKS(5U)) == ESP_OK);
}

bool CanDriver_Receive(twai_message_t *msg, uint32_t timeoutMs)
{
    return (twai_receive(msg, pdMS_TO_TICKS(timeoutMs)) == ESP_OK);
}

void CanDriver_CheckBus(void)
{
    twai_status_info_t info;

    if (twai_get_status_info(&info) == ESP_OK)
    {
        if (info.state == TWAI_STATE_BUS_OFF)
        {
            Serial.println("CAN bus-off, recovering");
            (void)twai_initiate_recovery();
        }
        else if (info.state == TWAI_STATE_STOPPED)
        {
            (void)twai_start();
        }
        else
        {
            /* running or recovering: nothing to do */
        }
    }
}
