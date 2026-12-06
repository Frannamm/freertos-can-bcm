/* CanRxTask: validate every received frame, update the Signal DB.
 * Checks (same as STM32 side): frame type, CRC, rolling counter, range. */
#include "app_config.h"
#include "can_driver.h"
#include "signal_db.h"
#include "app_can_rx.h"

typedef struct
{
    uint8_t last;
    bool    seen;
} CntState_t;

static CntState_t s_cntVehicle = { 0U, false };
static CntState_t s_cntHb      = { 0U, false };

static StaticTask_t s_tcb;
static StackType_t  s_stack[APP_STACK_RX];

/* Print a message only on the 1st, 17th, 33rd... fault, so the log never floods. */
static void LogFault(const char *what, uint16_t count)
{
    if ((count & 0x0FU) == 1U)
    {
        Serial.print("RX fault: ");
        Serial.print(what);
        Serial.print(" (#");
        Serial.print(count);
        Serial.println(")");
    }
}

static uint16_t s_nCrc = 0U;
static uint16_t s_nFrozen = 0U;
static uint16_t s_nRange = 0U;
static uint16_t s_nLost = 0U;

/* CRC then counter. Returns true if the frame can be used. */
static bool CheckFrame(const twai_message_t *m, CntState_t *st)
{
    bool    accept = false;
    uint8_t cnt;
    uint8_t lost;
    CntStatus_t cs;

    if (CanProto_CrcOk(m->identifier, m->data))
    {
        cnt = (uint8_t)(m->data[BYTE_COUNTER] & CNT_MASK);
        if (!st->seen)
        {
            st->seen = true;           /* first frame: no previous counter */
            st->last = cnt;
            accept   = true;
        }
        else
        {
            cs = CanProto_CheckCounter(st->last, cnt);
            if (cs == CNT_FROZEN)
            {
                (void)SignalDb_CountFault(FAULT_FROZEN, 1U);
                s_nFrozen++;
                LogFault("frozen counter", s_nFrozen);
            }
            else
            {
                if (cs == CNT_JUMP)
                {
                    lost = (uint8_t)((cnt - st->last - 1U) & CNT_MASK);
                    (void)SignalDb_CountFault(FAULT_LOST, lost);
                    s_nLost++;
                    LogFault("lost frames", s_nLost);
                }
                st->last = cnt;
                accept   = true;
            }
        }
    }
    else
    {
        (void)SignalDb_CountFault(FAULT_CRC, 1U);
        s_nCrc++;
        LogFault("bad CRC", s_nCrc);
    }
    return accept;
}

static bool VehicleRangeOk(const uint8_t *d)
{
    return ((d[0] <= THROTTLE_MAX) &&
            (d[1] <= 0x0FU) &&
            (d[2] <= (uint8_t)WIN_OBSTACLE) &&
            (d[3] <= 0x03U) &&
            (d[4] <= (uint8_t)MODE_RUNNING));
}

static void Process(const twai_message_t *m)
{
    const uint32_t now = (uint32_t)xTaskGetTickCount();

    /* standard data frames of 8 bytes only */
    if ((m->extd == 0U) && (m->rtr == 0U) && (m->data_length_code == CAN_DLC_STD))
    {
        if (m->identifier == CANID_VEHICLE_STATUS)
        {
            if (CheckFrame(m, &s_cntVehicle))
            {
                if (VehicleRangeOk(m->data))
                {
                    (void)SignalDb_UpdateVehicle(m->data[0], m->data[1], m->data[2],
                                                 m->data[3], m->data[4], now);
                }
                        else
        {
#if (APP_SELFTEST_MODE != 0)
            if (m->identifier == CANID_DRIVER_CMD)
            {
                Serial.print("RX own DRIVER_CMD: cmd=");
                Serial.print(m->data[0]);
                Serial.print(" crcOk=");
                Serial.println(CanProto_CrcOk(m->identifier, m->data) ? 1 : 0);
            }
#endif
        }
            }
        }
        else if (m->identifier == CANID_HEARTBEAT_STM)
        {
            if (CheckFrame(m, &s_cntHb))
            {
                if (m->data[0] == (uint8_t)NODE_STM32)
                {
                    (void)SignalDb_NoteHeartbeat(now);
                }
            }
        }
        else
        {
            /* other IDs (our own frames in self-test): ignored */
        }
    }
}

static void CanRxTask(void *arg)
{
    twai_message_t m;

    (void)arg;
    for (;;)
    {
        if (CanDriver_Receive(&m, 100U))
        {
            Process(&m);
        }
    }
}

bool AppCanRx_Start(void)
{
    TaskHandle_t h = xTaskCreateStaticPinnedToCore(CanRxTask, "CanRxTask", APP_STACK_RX, NULL,
                                                   APP_PRIO_RX, s_stack, &s_tcb, APP_CORE);
    return (h != NULL);
}
