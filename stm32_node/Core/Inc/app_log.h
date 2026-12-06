/*
 * app_log.h
 * Log messages go through a queue; only LogTask touches the UART.
 */

#ifndef APP_LOG_H
#define APP_LOG_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"

bool AppLog_Init(osMessageQueueId_t queue, UART_HandleTypeDef *huart);

/* Posts fixed text (include "\r\n" yourself). Never blocks. False if the queue is full. */
bool AppLog_Text(const char *text);

/* Posts "label=value\r\n". Never blocks. False if the queue is full. */
bool AppLog_Value(const char *label, uint32_t value);

/* Body of LogTask. Does not return. */
void AppLog_Run(void);

#endif /* APP_LOG_H */
