/*
 * app_types.h
 *
 *  Created on: Dec 2, 2026
 *      Author: LENOVO
 *
 * Message types and flags used by the STM32 node's queues and event group.
 * Written to follow MISRA C:2023 (not verified with a tool).
 */

#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdint.h>
#include "can_protocol.h"

/* ---------- CanRxQueue item: one received CAN frame ---------- */
typedef struct
{
    uint32_t id;                  /* 11-bit CAN ID                  */
    uint8_t  dlc;                 /* number of valid data bytes     */
    uint8_t  data[CAN_DLC_STD];   /* frame payload                  */
} RxMsg_t;

/* ---------- CanTxQueue item: a request to send one message ---------- */
#define TXREQ_VEHICLE_STATUS  1U
#define TXREQ_HEARTBEAT       2U

typedef struct
{
    uint8_t type;                 /* one of the TXREQ_xxx values    */
} TxReq_t;

/* ---------- LogQueue item: one line of text for the UART ---------- */
#define LOG_TEXT_LEN          48U

typedef struct
{
    char text[LOG_TEXT_LEN];      /* zero-terminated text           */
} LogMsg_t;

/* ---------- SystemEvents flags (use bits 0..23 only) ---------- */
#define EVT_IGNITION          (1U << 0U)
#define EVT_RUNNING           (1U << 1U)
#define EVT_COURTESY_EXPIRED  (1U << 2U)

#endif /* APP_TYPES_H */
