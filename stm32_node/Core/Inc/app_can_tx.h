/*
 * app_can_tx.h
 * CanTxTask body and the request function used by the timer callbacks.
 */

#ifndef APP_CAN_TX_H
#define APP_CAN_TX_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os2.h"

/* Starts the 20 ms and 100 ms timers, then serves transmit requests forever. */
void AppCanTx_Run(osMessageQueueId_t txQueue, osTimerId_t timer20, osTimerId_t timer100);

/* Called by the timer callbacks. Never blocks. False if the queue is full. */
bool AppCanTx_Request(uint8_t type);

/* Number of frames that could not be sent. */
uint32_t AppCanTx_GetFailed(void);

#endif /* APP_CAN_TX_H */
