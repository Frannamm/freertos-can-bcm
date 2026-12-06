/*
 * app_control.c
 * Written to follow MISRA C:2023 (not verified with a tool).
 *
 * Rules implemented:
 *  - mode: IGNITION at start, RUNNING while throttle >= 5 percent
 *  - window: a command moves it for 3 s, STOP or the opposite command interrupts
 *  - courtesy light: on while any door is open, off 10 s after the last door closes
 *  - CMD_LIGHT_TOGGLE toggles the headlight bit
 */

#include "app_control.h"
#include "app_time.h"
#include "app_log.h"
#include "can_protocol.h"
#include "app_types.h"
#include "signal_db.h"
#include "stm32f4xx_hal.h"
#include <stddef.h>
#include <stdbool.h>

#define CONTROL_PERIOD_MS   20U
#define WINDOW_TRAVEL_MS    3000U
#define COURTESY_MS         10000U
#define THROTTLE_RUN_MIN    5U
#define FLAGS_ERROR_BIT     0x80000000U

#define LED_PORT            GPIOE
#define LED_COURTESY_PIN    GPIO_PIN_11
#define LED_WIN_UP_PIN      GPIO_PIN_12
#define LED_WIN_DOWN_PIN    GPIO_PIN_13

typedef struct
{
    uint8_t  window;        /* WindowState_t value */
    uint32_t windowLeftMs;  /* remaining travel time */
    uint8_t  lights;        /* LIGHT_xxx bitmask */
    uint8_t  mode;          /* SysMode_t value */
    uint8_t  prevDoors;
} CtrlState_t;

static CtrlState_t sState =
{
    (uint8_t)WIN_STOPPED, 0U, 0U, (uint8_t)MODE_IGNITION, 0U
};

static GPIO_PinState prvPin(bool on)
{
    GPIO_PinState s = GPIO_PIN_RESET;

    if (on)
    {
        s = GPIO_PIN_SET;
    }
    return s;
}

static void prvApplyCommand(uint8_t cmd, CtrlState_t *st)
{
    switch (cmd)
    {
        case CMD_WINDOW_UP:
            st->window       = (uint8_t)WIN_MOVING_UP;
            st->windowLeftMs = WINDOW_TRAVEL_MS;
            break;

        case CMD_WINDOW_DOWN:
            st->window       = (uint8_t)WIN_MOVING_DOWN;
            st->windowLeftMs = WINDOW_TRAVEL_MS;
            break;

        case CMD_WINDOW_STOP:
            st->window       = (uint8_t)WIN_STOPPED;
            st->windowLeftMs = 0U;
            break;

        case CMD_LIGHT_TOGGLE:
            st->lights = (uint8_t)(st->lights ^ LIGHT_HEAD);
            break;

        default:
            break;
    }
}

static void prvUpdateWindow(CtrlState_t *st)
{
    const bool moving = (st->window == (uint8_t)WIN_MOVING_UP) ||
                        (st->window == (uint8_t)WIN_MOVING_DOWN);

    if (moving)
    {
        if (st->windowLeftMs > CONTROL_PERIOD_MS)
        {
            st->windowLeftMs -= CONTROL_PERIOD_MS;
        }
        else
        {
            st->windowLeftMs = 0U;
            st->window       = (uint8_t)WIN_STOPPED;
        }
    }
}

static void prvUpdateCourtesy(CtrlState_t *st, uint8_t doors,
                              osTimerId_t timer, osEventFlagsId_t events)
{
    uint32_t flags;

    if (doors != 0U)
    {
        st->lights = (uint8_t)(st->lights | LIGHT_COURTESY);
        if (st->prevDoors == 0U)
        {
            /* A door just opened: cancel the countdown (error if not running is fine). */
            (void)osTimerStop(timer);
        }
    }
    else
    {
        if (st->prevDoors != 0U)
        {
            /* The last door just closed: start the 10 s countdown. */
            (void)osTimerStart(timer, App_MsToTicks(COURTESY_MS));
        }
    }

    /* Timeout 0: only look, never wait. The flag is cleared when read. */
    flags = osEventFlagsWait(events, EVT_COURTESY_EXPIRED, osFlagsWaitAny, 0U);
    if (((flags & FLAGS_ERROR_BIT) == 0U) && ((flags & EVT_COURTESY_EXPIRED) != 0U))
    {
        if (doors == 0U)
        {
            st->lights = (uint8_t)(st->lights & (uint8_t)(~LIGHT_COURTESY));
        }
    }

    st->prevDoors = doors;
}

static void prvUpdateMode(CtrlState_t *st, uint8_t throttle, osEventFlagsId_t events)
{
    uint8_t newMode = (uint8_t)MODE_IGNITION;

    if (throttle >= THROTTLE_RUN_MIN)
    {
        newMode = (uint8_t)MODE_RUNNING;
    }

    if (newMode != st->mode)
    {
        st->mode = newMode;
        if (newMode == (uint8_t)MODE_RUNNING)
        {
            (void)osEventFlagsSet(events, EVT_RUNNING);
        }
        else
        {
            (void)osEventFlagsClear(events, EVT_RUNNING);
        }
        (void)AppLog_Value("mode", st->mode);
    }
}

static void prvDriveLeds(const CtrlState_t *st)
{
    HAL_GPIO_WritePin(LED_PORT, LED_COURTESY_PIN,
                      prvPin((st->lights & LIGHT_COURTESY) != 0U));
    HAL_GPIO_WritePin(LED_PORT, LED_WIN_UP_PIN,
                      prvPin(st->window == (uint8_t)WIN_MOVING_UP));
    HAL_GPIO_WritePin(LED_PORT, LED_WIN_DOWN_PIN,
                      prvPin(st->window == (uint8_t)WIN_MOVING_DOWN));
}

void AppControl_Run(osTimerId_t courtesyTimer, osEventFlagsId_t events)
{
    SignalData_t snap   = {0U};
    uint32_t     next   = osKernelGetTickCount();
    uint32_t     period = App_MsToTicks(CONTROL_PERIOD_MS);
    uint8_t      prevWindow;
    uint8_t      prevLights;

    if ((courtesyTimer != NULL) && (events != NULL))
    {
        (void)osEventFlagsSet(events, EVT_IGNITION);

        for (;;)
        {
            next += period;
            if (osDelayUntil(next) != osOK)
            {
                next = osKernelGetTickCount();   /* we were late: resynchronise */
            }

            if (SigDB_GetSnapshot(&snap))
            {
                prevWindow = sState.window;
                prevLights = sState.lights;

                if (snap.driverCmd != (uint8_t)CMD_NONE)
                {
                    prvApplyCommand(snap.driverCmd, &sState);
                    /* Consume the command so it is not applied twice. */
                    (void)SigDB_SetDriverCmd((uint8_t)CMD_NONE);
                }

                prvUpdateWindow(&sState);
                prvUpdateCourtesy(&sState, snap.doors, courtesyTimer, events);
                prvUpdateMode(&sState, snap.throttle, events);
                prvDriveLeds(&sState);

                (void)SigDB_SetOutputs(sState.window, sState.lights, sState.mode);

                if (prevWindow != sState.window)
                {
                    (void)AppLog_Value("window", sState.window);
                }
                if (prevLights != sState.lights)
                {
                    (void)AppLog_Value("lights", sState.lights);
                }
            }
        }
    }
}
