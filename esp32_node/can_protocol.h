/*
 * can_protocol.h
 * Shared CAN interface contract for the STM32 and ESP32 nodes.
 * Written to follow MISRA C:2023 (not verified with a tool).
 */

#ifndef CAN_PROTOCOL_H
#define CAN_PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

/* ---------- 1. Bus (documentation only, hardware is set elsewhere) ---------- */
#define CAN_BITRATE_BPS       500000U

/* ---------- 2. Message IDs (one sender per ID) ---------- */
#define CANID_VEHICLE_STATUS  0x100U   /* STM32 to ESP32, every 20 ms  */
#define CANID_DRIVER_CMD      0x300U   /* ESP32 to STM32, on button    */
#define CANID_HEARTBEAT_STM   0x7F0U   /* STM32 to ESP32, every 100 ms */
#define CANID_HEARTBEAT_ESP   0x7F1U   /* ESP32 to STM32, every 100 ms */

/* ---------- 3. Timing ---------- */
#define PERIOD_VEHICLE_MS     20U
#define PERIOD_HEARTBEAT_MS   100U
#define TIMEOUT_FACTOR        3U
#define TIMEOUT_VEHICLE_MS    (PERIOD_VEHICLE_MS * TIMEOUT_FACTOR)
#define TIMEOUT_HEARTBEAT_MS  (PERIOD_HEARTBEAT_MS * TIMEOUT_FACTOR)

/* ---------- 4. Frame layout ----------
 * Every frame has 8 bytes. Byte 6 = rolling counter (0..15),
 * byte 7 = CRC-8 over bytes 0..6.
 *
 * VEHICLE_STATUS (0x100)
 *   [0] throttle percent (0..100)   [1] doors bitmask
 *   [2] window state                [3] lights bitmask
 *   [4] system mode                 [5] reserved
 * DRIVER_CMD (0x300)
 *   [0] command                     [1] parameter     [2..5] reserved
 * HEARTBEAT (0x7F0 and 0x7F1)
 *   [0] node id                     [1] node mode     [2..5] reserved
 */
#define CAN_DLC_STD           8U
#define CNT_MASK              0x0FU
#define BYTE_COUNTER          6U
#define BYTE_CRC              7U

/* ---------- 5. Enums and bitmasks ---------- */
typedef enum
{
    NODE_STM32 = 1,
    NODE_ESP32 = 2
} NodeId_t;

typedef enum
{
    MODE_OFF      = 0,
    MODE_IGNITION = 1,
    MODE_RUNNING  = 2
} SysMode_t;

#define DOOR_FL        (1U << 0U)
#define DOOR_FR        (1U << 1U)
#define DOOR_RL        (1U << 2U)
#define DOOR_RR        (1U << 3U)

#define LIGHT_COURTESY (1U << 0U)
#define LIGHT_HEAD     (1U << 1U)

typedef enum
{
    WIN_STOPPED     = 0,
    WIN_MOVING_UP   = 1,
    WIN_MOVING_DOWN = 2,
    WIN_OBSTACLE    = 3
} WindowState_t;

typedef enum
{
    CMD_NONE         = 0,
    CMD_WINDOW_UP    = 1,
    CMD_WINDOW_DOWN  = 2,
    CMD_WINDOW_STOP  = 3,
    CMD_LIGHT_TOGGLE = 4
} DriverCmd_t;

/* ---------- 6. Valid range ---------- */
#define THROTTLE_MAX          100U

/* ---------- 7. Helper functions ---------- */

/* CRC-8, polynomial 0x07, bit by bit. */
static inline uint8_t CanProto_Crc8(const uint8_t *d, uint8_t len, uint8_t init)
{
    uint8_t crc = init;
    uint8_t shifted;
    uint8_t i;
    uint8_t b;

    for (i = 0U; i < len; i++)
    {
        crc ^= d[i];
        for (b = 0U; b < 8U; b++)
        {
            shifted = (uint8_t)(crc << 1U);
            if ((crc & 0x80U) != 0U)
            {
                crc = (uint8_t)(shifted ^ 0x07U);
            }
            else
            {
                crc = shifted;
            }
        }
    }
    return crc;
}

/* Turns the 11-bit ID into a one-byte starting value for the CRC. */
static inline uint8_t CanProto_Seed(uint32_t id)
{
    return (uint8_t)((id ^ (id >> 8U)) & 0xFFU);
}

/* TX side: call after filling bytes 0..5. */
static inline void CanProto_Finalize(uint32_t id, uint8_t *d, uint8_t counter)
{
    d[BYTE_COUNTER] = (uint8_t)(counter & CNT_MASK);
    d[BYTE_CRC]     = CanProto_Crc8(d, BYTE_CRC, CanProto_Seed(id));
}

/* RX side: true if the CRC in the frame is correct. */
static inline bool CanProto_CrcOk(uint32_t id, const uint8_t *d)
{
    const uint8_t expected = CanProto_Crc8(d, BYTE_CRC, CanProto_Seed(id));

    return (d[BYTE_CRC] == expected);
}

/* RX side: compare the previous counter with the new one. */
typedef enum
{
    CNT_OK     = 0,
    CNT_FROZEN = 1,
    CNT_JUMP   = 2
} CntStatus_t;

static inline CntStatus_t CanProto_CheckCounter(uint8_t last, uint8_t now)
{
    const uint8_t lastMasked = (uint8_t)(last & CNT_MASK);
    const uint8_t nowMasked  = (uint8_t)(now & CNT_MASK);
    const uint8_t expected   = (uint8_t)((lastMasked + 1U) & CNT_MASK);
    CntStatus_t result;

    if (nowMasked == lastMasked)
    {
        result = CNT_FROZEN;
    }
    else if (nowMasked == expected)
    {
        result = CNT_OK;
    }
    else
    {
        result = CNT_JUMP;
    }
    return result;
}

#endif /* CAN_PROTOCOL_H */