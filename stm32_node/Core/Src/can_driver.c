/*
 * can_driver.c
 * Thin layer over the STM32 HAL CAN driver.
 * Written to follow MISRA C:2023 (not verified with a tool).
 */

#include "can_driver.h"
#include "can_protocol.h"
#include "app_types.h"
#include <stddef.h>

/* Private data */
static CAN_HandleTypeDef  *sCan       = NULL;
static osMessageQueueId_t  sRxQueue   = NULL;
static osSemaphoreId_t     sTxSem     = NULL;
static volatile uint32_t   sRxDropped = 0U;

/* ---------- Public functions ---------- */

bool CanDrv_Init(CAN_HandleTypeDef *hcan,
                 osMessageQueueId_t rxQueue,
                 osSemaphoreId_t txSem)
{
    bool result = false;
    CAN_FilterTypeDef filter = {0};

    if ((hcan != NULL) && (rxQueue != NULL) && (txSem != NULL))
    {
        sCan     = hcan;
        sRxQueue = rxQueue;
        sTxSem   = txSem;

        /* Accept every standard frame into FIFO0 (narrow it later). */
        filter.FilterBank           = 14U;
        filter.FilterMode           = CAN_FILTERMODE_IDMASK;
        filter.FilterScale          = CAN_FILTERSCALE_32BIT;
        filter.FilterIdHigh         = 0U;
        filter.FilterIdLow          = 0U;
        filter.FilterMaskIdHigh     = 0U;
        filter.FilterMaskIdLow      = 0U;
        filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
        filter.FilterActivation     = CAN_FILTER_ENABLE;
        filter.SlaveStartFilterBank = 14U;

        if (HAL_CAN_ConfigFilter(sCan, &filter) == HAL_OK)
        {
            if (HAL_CAN_Start(sCan) == HAL_OK)
            {
                if (HAL_CAN_ActivateNotification(sCan,
                        CAN_IT_RX_FIFO0_MSG_PENDING | CAN_IT_TX_MAILBOX_EMPTY) == HAL_OK)
                {
                    result = true;
                }
            }
        }
    }
    return result;
}

bool CanDrv_Send(uint32_t id, const uint8_t *data, uint8_t dlc)
{
    bool result = false;
    CAN_TxHeaderTypeDef hdr;
    uint32_t mailbox = 0U;

    if ((sCan != NULL) && (sTxSem != NULL) && (data != NULL) && (dlc <= CAN_DLC_STD))
    {
        /* Take one mailbox slot; do not wait. */
        if (osSemaphoreAcquire(sTxSem, 0U) == osOK)
        {
            hdr.StdId              = id;
            hdr.ExtId              = 0U;
            hdr.IDE                = CAN_ID_STD;
            hdr.RTR                = CAN_RTR_DATA;
            hdr.DLC                = dlc;
            hdr.TransmitGlobalTime = DISABLE;

            if (HAL_CAN_AddTxMessage(sCan, &hdr, data, &mailbox) == HAL_OK)
            {
                result = true;
            }
            else
            {
                /* Frame was not queued, so give the slot back. */
                (void)osSemaphoreRelease(sTxSem);
            }
        }
    }
    return result;
}

uint32_t CanDrv_GetRxDropped(void)
{
    return sRxDropped;
}

/* ---------- Interrupt callbacks (override the weak HAL versions) ---------- */

static void prvTxSlotFree(void)
{
    if (sTxSem != NULL)
    {
        /* Result ignored on purpose: an interrupt cannot react to a failure. */
        (void)osSemaphoreRelease(sTxSem);
    }
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef hdr;
    RxMsg_t msg = {0U, 0U, {0U}};

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &hdr, msg.data) == HAL_OK)
    {
        if ((hdr.IDE == CAN_ID_STD) && (hdr.RTR == CAN_RTR_DATA) && (sRxQueue != NULL))
        {
            msg.id  = hdr.StdId;
            msg.dlc = (uint8_t)hdr.DLC;

            /* In an interrupt the timeout must be 0. */
            if (osMessageQueuePut(sRxQueue, &msg, 0U, 0U) != osOK)
            {
                sRxDropped++;
            }
        }
    }
}

void HAL_CAN_TxMailbox0CompleteCallback(CAN_HandleTypeDef *hcan)
{
    (void)hcan;
    prvTxSlotFree();
}

void HAL_CAN_TxMailbox1CompleteCallback(CAN_HandleTypeDef *hcan)
{
    (void)hcan;
    prvTxSlotFree();
}

void HAL_CAN_TxMailbox2CompleteCallback(CAN_HandleTypeDef *hcan)
{
    (void)hcan;
    prvTxSlotFree();
}

void HAL_CAN_TxMailbox0AbortCallback(CAN_HandleTypeDef *hcan)
{
    (void)hcan;
    prvTxSlotFree();
}

void HAL_CAN_TxMailbox1AbortCallback(CAN_HandleTypeDef *hcan)
{
    (void)hcan;
    prvTxSlotFree();
}

void HAL_CAN_TxMailbox2AbortCallback(CAN_HandleTypeDef *hcan)
{
    (void)hcan;
    prvTxSlotFree();
}
