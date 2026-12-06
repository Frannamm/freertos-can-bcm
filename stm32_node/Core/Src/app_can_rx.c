/*
 * app_can_rx.c
 * CanRxTask body: validates received frames and updates the Signal DB.
 * Written to follow MISRA C:2023 (not verified with a tool).
 */

#include "app_can_rx.h"
#include "can_protocol.h"
#include "app_types.h"
#include "signal_db.h"
#include <stddef.h>

/* Remembers the last counter seen for one message ID. */
typedef struct
{
    uint8_t last;
    bool    seen;
} CntState_t;

static CntState_t sCmdCnt = {0U, false};   /* DRIVER_CMD   (0x300) */
static CntState_t sHbCnt  = {0U, false};   /* HEARTBEAT_ESP (0x7F1) */

/* Returns true if the frame may be used: length, CRC and counter checks. */
static bool prvCheckFrame(const RxMsg_t *msg, CntState_t *state)
{
    bool        ok = true;
    uint8_t     now;
    CntStatus_t cs;

    if (msg->dlc != CAN_DLC_STD)
    {
        ok = false;
    }
    else if (!CanProto_CrcOk(msg->id, msg->data))
    {
        /* The fault is counted inside the Signal DB; nothing else to do. */
        (void)SigDB_CountFault(SIGDB_FAULT_CRC);
        ok = false;
    }
    else
    {
        now = (uint8_t)(msg->data[BYTE_COUNTER] & CNT_MASK);

        if (state->seen)
        {
            cs = CanProto_CheckCounter(state->last, now);
            if (cs != CNT_OK)
            {
                (void)SigDB_CountFault(SIGDB_FAULT_COUNTER);
                if (cs == CNT_FROZEN)
                {
                    ok = false;     /* repeated frame: do not use */
                }
            }                       /* CNT_JUMP: frames lost, data is still fresh */
        }
        state->last = now;
        state->seen = true;
    }
    return ok;
}

/* Decides what to do with one received frame, by CAN ID. */
static void prvHandleFrame(const RxMsg_t *msg)
{
    switch (msg->id)
    {
        case CANID_DRIVER_CMD:
            if (prvCheckFrame(msg, &sCmdCnt))
            {
                if (msg->data[0] <= (uint8_t)CMD_LIGHT_TOGGLE)
                {
                    (void)SigDB_SetDriverCmd(msg->data[0]);
                }
            }
            break;

        case CANID_HEARTBEAT_ESP:
            if (prvCheckFrame(msg, &sHbCnt))
            {
                if (msg->data[0] == (uint8_t)NODE_ESP32)
                {
                    (void)SigDB_NoteHeartbeat(osKernelGetTickCount());
                }
            }
            break;

        default:
            /* Other IDs (including our own frames in loopback) are ignored. */
            break;
    }
}

void AppCanRx_Run(osMessageQueueId_t rxQueue)
{
    RxMsg_t msg = {0U, 0U, {0U}};

    if (rxQueue != NULL)
    {
        for (;;)
        {
            if (osMessageQueueGet(rxQueue, &msg, NULL, osWaitForever) == osOK)
            {
                prvHandleFrame(&msg);
            }
        }
    }
}
