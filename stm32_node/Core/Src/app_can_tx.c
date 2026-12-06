/*
 * app_can_tx.c
 * Builds frames from a Signal DB snapshot and sends them.
 * Written to follow MISRA C:2023 (not verified with a tool).
 */

#include "app_can_tx.h"
#include "app_time.h"
#include "app_log.h"
#include "can_protocol.h"
#include "can_driver.h"
#include "app_types.h"
#include "signal_db.h"
#include <stddef.h>

static osMessageQueueId_t sTxQueue = NULL;
static uint8_t  sVehicleCnt   = 0U;
static uint8_t  sHeartbeatCnt = 0U;
static uint32_t sFailed       = 0U;

static bool prvSendVehicle(void)
{
    bool         result = false;
    SignalData_t snap   = {0U};
    uint8_t      frame[CAN_DLC_STD] = {0U};

    if (SigDB_GetSnapshot(&snap))
    {
        frame[0] = snap.throttle;
        frame[1] = snap.doors;
        frame[2] = snap.window;
        frame[3] = snap.lights;
        frame[4] = snap.mode;

        CanProto_Finalize(CANID_VEHICLE_STATUS, frame, sVehicleCnt);

        if (CanDrv_Send(CANID_VEHICLE_STATUS, frame, CAN_DLC_STD))
        {
            /* Count up only when the frame really went out. */
            sVehicleCnt = (uint8_t)((sVehicleCnt + 1U) & CNT_MASK);
            result = true;
        }
    }
    return result;
}

static bool prvSendHeartbeat(void)
{
    bool         result = false;
    SignalData_t snap   = {0U};
    uint8_t      frame[CAN_DLC_STD] = {0U};

    if (SigDB_GetSnapshot(&snap))
    {
        frame[0] = (uint8_t)NODE_STM32;
        frame[1] = snap.mode;

        CanProto_Finalize(CANID_HEARTBEAT_STM, frame, sHeartbeatCnt);

        if (CanDrv_Send(CANID_HEARTBEAT_STM, frame, CAN_DLC_STD))
        {
            sHeartbeatCnt = (uint8_t)((sHeartbeatCnt + 1U) & CNT_MASK);
            result = true;
        }
    }
    return result;
}

bool AppCanTx_Request(uint8_t type)
{
    bool    result = false;
    TxReq_t req;

    if (sTxQueue != NULL)
    {
        req.type = type;
        /* Timeout 0: a timer callback must never block. */
        result = (osMessageQueuePut(sTxQueue, &req, 0U, 0U) == osOK);
    }
    return result;
}

uint32_t AppCanTx_GetFailed(void)
{
    return sFailed;
}

void AppCanTx_Run(osMessageQueueId_t txQueue, osTimerId_t timer20, osTimerId_t timer100)
{
    TxReq_t req = {0U};
    bool    sent;
    bool    timersOk;

    if ((txQueue != NULL) && (timer20 != NULL) && (timer100 != NULL))
    {
        sTxQueue = txQueue;

        timersOk = (osTimerStart(timer20,  App_MsToTicks(PERIOD_VEHICLE_MS))   == osOK);
        timersOk = (osTimerStart(timer100, App_MsToTicks(PERIOD_HEARTBEAT_MS)) == osOK) && timersOk;

        if (timersOk)
        {
            for (;;)
            {
                if (osMessageQueueGet(sTxQueue, &req, NULL, osWaitForever) == osOK)
                {
                    sent = true;
                    switch (req.type)
                    {
                        case TXREQ_VEHICLE_STATUS:
                            sent = prvSendVehicle();
                            break;

                        case TXREQ_HEARTBEAT:
                            sent = prvSendHeartbeat();
                            break;

                        default:
                            break;
                    }

                    if (!sent)
                    {
                        sFailed++;
                    }
                }
            }
        }
        else
        {
            (void)AppLog_Text("TX timers failed\r\n");
        }
    }
}
