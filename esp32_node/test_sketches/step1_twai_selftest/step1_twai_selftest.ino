/* STEP 1 - TWAI self-test, no transceiver needed.
 * Wiring: ONE jumper wire between GPIO17 (TX) and GPIO16 (RX).
 * Expected Serial Monitor (115200): "TWAI started" then a received frame every second. */
#include "driver/twai.h"

#define PIN_TX GPIO_NUM_17
#define PIN_RX GPIO_NUM_16

void setup()
{
    Serial.begin(115200);
    delay(500);

    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(PIN_TX, PIN_RX, TWAI_MODE_NO_ACK);
    twai_timing_config_t  t = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t  f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g, &t, &f) != ESP_OK) { Serial.println("install failed"); return; }
    if (twai_start() != ESP_OK)                    { Serial.println("start failed");   return; }
    Serial.println("TWAI started (500 kbit/s, no-ack self-test)");
}

void loop()
{
    static uint8_t counter = 0;
    twai_message_t tx = {};
    twai_message_t rx = {};

    tx.identifier = 0x123;
    tx.data_length_code = 8;
    tx.self = 1;                         /* ask to receive our own frame */
    tx.data[0] = counter;
    counter++;

    if (twai_transmit(&tx, pdMS_TO_TICKS(100)) == ESP_OK)
    {
        if (twai_receive(&rx, pdMS_TO_TICKS(100)) == ESP_OK)
        {
            Serial.print("RX id=0x");
            Serial.print(rx.identifier, HEX);
            Serial.print(" data[0]=");
            Serial.println(rx.data[0]);
        }
        else
        {
            Serial.println("sent, but nothing received: check the TX-RX jumper");
        }
    }
    else
    {
        Serial.println("transmit failed");
    }
    delay(1000);
}
