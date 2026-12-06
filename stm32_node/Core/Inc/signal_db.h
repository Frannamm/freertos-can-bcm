/*
 * signal_db.h
 * Shared vehicle data, protected by a mutex.
 */

#ifndef SIGNAL_DB_H
#define SIGNAL_DB_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os2.h"

typedef struct
{
    uint8_t  throttle;
    uint8_t  doors;
    uint8_t  window;
    uint8_t  lights;
    uint8_t  mode;
    uint8_t  driverCmd;
    uint32_t heartbeatTick;
    uint32_t crcFaults;
    uint32_t counterFaults;
} SignalData_t;

/* Valid values for SigDB_CountFault(kind). */
typedef enum
{
    SIGDB_FAULT_CRC     = 0U,
    SIGDB_FAULT_COUNTER = 1U
} SigDbFault_t;

/* Stores the mutex handle and clears the data. Returns false if the handle is NULL. */
bool SigDB_Init(osMutexId_t mutexHandle);

/* Called by SensorTask. Returns false if the operation failed. */
bool SigDB_SetInputs(uint8_t throttle, uint8_t doors);

/* Called by ControlTask. Returns false if the operation failed. */
bool SigDB_SetOutputs(uint8_t window, uint8_t lights, uint8_t mode);

/* Called by CanRxTask. Returns false if the operation failed. */
bool SigDB_SetDriverCmd(uint8_t cmd);

/* Called by CanRxTask. Returns false if the operation failed. */
bool SigDB_NoteHeartbeat(uint32_t tick);

/* Called by CanRxTask. Returns false if the operation failed or kind is invalid. */
bool SigDB_CountFault(SigDbFault_t kind);

/* Called by any task. Fills *out with a consistent copy. Returns false on failure. */
bool SigDB_GetSnapshot(SignalData_t *out);

#endif /* SIGNAL_DB_H */
