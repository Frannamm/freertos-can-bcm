/*
 * can_driver.h
 * Thin layer over the STM32 HAL CAN driver.
 * Written to follow MISRA C:2023 (not verified with a tool).
 */

#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"

/* Sets the filter, starts CAN and enables interrupts.
 * Call from a task (scheduler running). Returns false on failure. */
bool CanDrv_Init(CAN_HandleTypeDef *hcan,
                 osMessageQueueId_t rxQueue,
                 osSemaphoreId_t txSem);

/* Sends one standard-ID data frame. Returns false if no mailbox is free
 * or the arguments are invalid. */
bool CanDrv_Send(uint32_t id, const uint8_t *data, uint8_t dlc);

/* Number of received frames lost because CanRxQueue was full. */
uint32_t CanDrv_GetRxDropped(void);

#endif /* CAN_DRIVER_H */
