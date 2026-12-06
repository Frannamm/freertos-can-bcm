#ifndef SIGNAL_DB_H
#define SIGNAL_DB_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    FAULT_CRC = 0,
    FAULT_LOST,
    FAULT_FROZEN,
    FAULT_RANGE
} FaultKind_t;

typedef struct
{
    uint8_t  throttle;
    uint8_t  doors;
    uint8_t  window;
    uint8_t  lights;
    uint8_t  mode;
    uint32_t lastValidTick;      /* tick of last valid VEHICLE_STATUS (1 tick = 1 ms) */
    uint32_t lastHeartbeatTick;  /* tick of last valid heartbeat 0x7F0 */
    bool     everReceived;
    uint16_t crcFaults;
    uint16_t lostFrames;
    uint16_t frozenFaults;
    uint16_t rangeFaults;
} SignalDb_t;

bool SignalDb_Init(void);
bool SignalDb_UpdateVehicle(uint8_t throttle, uint8_t doors, uint8_t window,
                            uint8_t lights, uint8_t mode, uint32_t nowTick);
bool SignalDb_NoteHeartbeat(uint32_t nowTick);
bool SignalDb_CountFault(FaultKind_t kind, uint16_t amount);
bool SignalDb_Snapshot(SignalDb_t *out);              /* copy under mutex, then release */
bool SignalDb_IsEcuAlive(const SignalDb_t *snap, uint32_t nowTick);

#endif
