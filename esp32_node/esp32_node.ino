
#include "../shared/can_protocol.h"

void setup()
{
    Serial.begin(115200);
    delay(500);

    uint8_t frame[CAN_DLC_STD] = {0};
    frame[0] = (uint8_t)NODE_ESP32;
    frame[1] = (uint8_t)MODE_OFF;
    CanProto_Finalize(CANID_HEARTBEAT_ESP, frame, 1U);

    Serial.println("ESP32 node started");
    Serial.print("CRC ok: ");
    Serial.println(CanProto_CrcOk(CANID_HEARTBEAT_ESP, frame) ? 1 : 0);
}

void loop()
{
    vTaskDelay(pdMS_TO_TICKS(1000));
}
