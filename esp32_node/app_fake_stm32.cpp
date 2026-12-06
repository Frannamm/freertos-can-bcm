/* Fake STM32: sends VEHICLE_STATUS every 20 ms, optionally with an injected fault
 * (see APP_FAKE_FAULT in app_config.h). It uses the same RX path as the real bus. */
#include "app_config.h"
#include "can_driver.h"
#include "app_fake_stm32.h"

static StaticTask_t s_tcb;
static StackType_t  s_stack[APP_STACK_FAKE];

static void FakeTask(void *arg)
{
    TickType_t last = xTaskGetTickCount();
    uint32_t n = 0U;
    uint8_t cnt = 0U;
    uint8_t d[CAN_DLC_STD];
    bool send;

    (void)arg;
    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(PERIOD_VEHICLE_MS));
        n++;
        send = true;

        d[0] = (uint8_t)((n / 2U) % 101U);                 /* throttle ramp 0..100 */
        d[1] = (uint8_t)((n / 100U) & 0x0FU);              /* doors change every 2 s */
        d[2] = (uint8_t)((n / 250U) & 0x03U);              /* window state */
        d[3] = (uint8_t)((n / 150U) & 0x03U);              /* lights */
        d[4] = (uint8_t)MODE_RUNNING;
        d[5] = 0U;

#if (APP_FAKE_FAULT == 4)
        if ((n % 50U) == 0U) { d[0] = 120U; }              /* impossible throttle */
#endif
        CanProto_Finalize(CANID_VEHICLE_STATUS, d, cnt);
#if (APP_FAKE_FAULT == 1)
        if ((n % 50U) == 0U) { d[BYTE_CRC] ^= 0x01U; }     /* corrupt the CRC */
#endif
#if (APP_FAKE_FAULT == 5)
        if (n > 500U) { send = false; }                    /* sender stops after 10 s */
#endif
        if (send)
        {
            (void)CanDriver_Send(CANID_VEHICLE_STATUS, d);
        }

#if (APP_FAKE_FAULT == 2)
        if (n <= 250U) { cnt = (uint8_t)((cnt + 1U) & CNT_MASK); }   /* freezes after 5 s */
#elif (APP_FAKE_FAULT == 3)
        if ((n % 50U) == 0U) { cnt = (uint8_t)((cnt + 4U) & CNT_MASK); }   /* skip 3 values */
        else                 { cnt = (uint8_t)((cnt + 1U) & CNT_MASK); }
#else
        cnt = (uint8_t)((cnt + 1U) & CNT_MASK);
#endif
    }
}

bool AppFake_Start(void)
{
    TaskHandle_t h = xTaskCreateStaticPinnedToCore(FakeTask, "FakeStm32", APP_STACK_FAKE, NULL,
                                                   APP_PRIO_FAKE, s_stack, &s_tcb, APP_CORE);
    return (h != NULL);
}
