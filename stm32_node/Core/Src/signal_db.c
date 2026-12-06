/*
 * signal_db.c
 * Shared vehicle data, protected by a mutex.
 * Written to follow MISRA C:2023 (not verified with a tool).
 */

#include "signal_db.h"
#include "can_protocol.h"
#include <stddef.h>

#define SIGDB_LOCK_TIMEOUT_TICKS  10U

/* Private data: only this file can touch it. */
static SignalData_t sDb;
static osMutexId_t  sMutex = NULL;

/* ---------- Private helpers ---------- */

static bool prvLock(void)
{
    bool ok = false;

    if (sMutex != NULL)
    {
        if (osMutexAcquire(sMutex, SIGDB_LOCK_TIMEOUT_TICKS) == osOK)
        {
            ok = true;
        }
    }
    return ok;
}

static bool prvUnlock(void)
{
    return (osMutexRelease(sMutex) == osOK);
}

/* ---------- Public functions ---------- */

bool SigDB_Init(osMutexId_t mutexHandle)
{
    bool result = false;

    if (mutexHandle != NULL)
    {
        sMutex = mutexHandle;

        sDb.throttle      = 0U;
        sDb.doors         = 0U;
        sDb.window        = 0U;
        sDb.lights        = 0U;
        sDb.mode          = (uint8_t)MODE_OFF;
        sDb.driverCmd     = 0U;
        sDb.heartbeatTick = 0U;
        sDb.crcFaults     = 0U;
        sDb.counterFaults = 0U;

        result = true;
    }
    return result;
}

bool SigDB_SetInputs(uint8_t throttle, uint8_t doors)
{
    bool result = false;

    if (prvLock())
    {
        sDb.throttle = throttle;
        sDb.doors    = doors;
        result = prvUnlock();
    }
    return result;
}

bool SigDB_SetOutputs(uint8_t window, uint8_t lights, uint8_t mode)
{
    bool result = false;

    if (prvLock())
    {
        sDb.window = window;
        sDb.lights = lights;
        sDb.mode   = mode;
        result = prvUnlock();
    }
    return result;
}

bool SigDB_SetDriverCmd(uint8_t cmd)
{
    bool result = false;

    if (prvLock())
    {
        sDb.driverCmd = cmd;
        result = prvUnlock();
    }
    return result;
}

bool SigDB_NoteHeartbeat(uint32_t tick)
{
    bool result = false;

    if (prvLock())
    {
        sDb.heartbeatTick = tick;
        result = prvUnlock();
    }
    return result;
}

bool SigDB_CountFault(SigDbFault_t kind)
{
    bool result = false;
    bool valid  = true;
    bool unlocked;

    if (prvLock())
    {
        switch (kind)
        {
            case SIGDB_FAULT_CRC:
                sDb.crcFaults++;
                break;

            case SIGDB_FAULT_COUNTER:
                sDb.counterFaults++;
                break;

            default:
                valid = false;
                break;
        }

        unlocked = prvUnlock();
        result   = (unlocked && valid);
    }
    return result;
}

bool SigDB_GetSnapshot(SignalData_t *out)
{
    bool result = false;

    if (out != NULL)
    {
        if (prvLock())
        {
            *out   = sDb;
            result = prvUnlock();
        }
    }
    return result;
}
