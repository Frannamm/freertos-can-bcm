#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/twai.h"

bool CanDriver_Init(void);                                   /* install + start, 500 kbit/s */
bool CanDriver_Send(uint32_t id, const uint8_t *data8);      /* 8-byte standard frame */
bool CanDriver_Receive(twai_message_t *msg, uint32_t timeoutMs);
void CanDriver_CheckBus(void);                               /* bus-off / stopped recovery */

#endif
