/*
 * app_time.h
 * Converts milliseconds to kernel ticks (works for any tick rate).
 */

#ifndef APP_TIME_H
#define APP_TIME_H

#include <stdint.h>
#include "cmsis_os2.h"

static inline uint32_t App_MsToTicks(uint32_t ms)
{
    return (ms * osKernelGetTickFreq()) / 1000U;
}

#endif /* APP_TIME_H */
