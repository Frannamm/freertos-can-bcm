#include <string.h>
#include "app_config.h"
#include "signal_db.h"

#define DB_LOCK_TIMEOUT_MS 5U

static SignalDb_t        s_db;
static StaticSemaphore_t s_mutexBuf;
static SemaphoreHandle_t s_mutex = NULL;

bool SignalDb_Init(void)
{
    (void)memset(&s_db, 0, sizeof(s_db));
    s_mutex = xSemaphoreCreateMutexStatic(&s_mutexBuf);   /* mutex: priority inheritance */
    return (s_mutex != NULL);
}

static bool Lock(void)
{
    return (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(DB_LOCK_TIMEOUT_MS)) == pdTRUE);
}

static void Unlock(void)
{
    (void)xSemaphoreGive(s_mutex);
}

bool SignalDb_UpdateVehicle(uint8_t throttle, uint8_t doors, uint8_t window,
                            uint8_t lights, uint8_t mode, uint32_t nowTick)
{
    const bool ok = Lock();

    if (ok)
    {
        s_db.throttle      = throttle;
        s_db.doors         = doors;
        s_db.window        = window;
        s_db.lights        = lights;
        s_db.mode          = mode;
        s_db.lastValidTick = nowTick;
        s_db.everReceived  = true;
        Unlock();
    }
    return ok;
}

bool SignalDb_NoteHeartbeat(uint32_t nowTick)
{
    const bool ok = Lock();

    if (ok)
    {
        s_db.lastHeartbeatTick = nowTick;
        Unlock();
    }
    return ok;
}

bool SignalDb_CountFault(FaultKind_t kind, uint16_t amount)
{
    const bool ok = Lock();

    if (ok)
    {
        switch (kind)
        {
            case FAULT_CRC:    s_db.crcFaults    = (uint16_t)(s_db.crcFaults + amount);    break;
            case FAULT_LOST:   s_db.lostFrames   = (uint16_t)(s_db.lostFrames + amount);   break;
            case FAULT_FROZEN: s_db.frozenFaults = (uint16_t)(s_db.frozenFaults + amount); break;
            case FAULT_RANGE:  s_db.rangeFaults  = (uint16_t)(s_db.rangeFaults + amount);  break;
            default:                                                                         break;
        }
        Unlock();
    }
    return ok;
}

bool SignalDb_Snapshot(SignalDb_t *out)
{
    const bool ok = Lock();

    if (ok)
    {
        *out = s_db;
        Unlock();
    }
    return ok;
}

bool SignalDb_IsEcuAlive(const SignalDb_t *snap, uint32_t nowTick)
{
    const uint32_t age = nowTick - snap->lastValidTick;   /* unsigned: safe at wrap-around */

    return (snap->everReceived && (age <= TIMEOUT_VEHICLE_MS));
}
