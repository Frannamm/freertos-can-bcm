/*
 * app_can_rx.h
 * CanRxTask body: validates received frames and updates the Signal DB.
 */

#ifndef APP_CAN_RX_H
#define APP_CAN_RX_H

#include "cmsis_os2.h"

/* Runs forever. Returns immediately only if rxQueue is NULL. */
void AppCanRx_Run(osMessageQueueId_t rxQueue);

#endif /* APP_CAN_RX_H */
