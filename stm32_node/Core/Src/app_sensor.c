/*
 * app_sensor.c
 * Written to follow MISRA C:2023 (not verified with a tool).
 * Inputs are active low (switch to GND, pull-up enabled in the .ioc).
 */

#include "app_sensor.h"
#include "app_time.h"
#include "can_protocol.h"
#include "signal_db.h"
#include <stddef.h>
#include <stdbool.h>

#define SENSOR_PERIOD_MS   10U
#define DEBOUNCE_SAMPLES   3U
#define ADC_MAX            4095U
#define ADC_TIMEOUT_MS     5U

#define IN_DOOR_1          0U
#define IN_DOOR_2          1U
#define IN_WIN_UP          2U
#define IN_WIN_DOWN        3U
#define IN_COUNT           4U

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pin;
    uint8_t       count;     /* samples that disagree with the stable state */
    bool          pressed;   /* debounced state: true = pin low */
} Input_t;

static Input_t sInputs[IN_COUNT] =
{
    {GPIOD, GPIO_PIN_8,  0U, false},
    {GPIOD, GPIO_PIN_9,  0U, false},
    {GPIOD, GPIO_PIN_10, 0U, false},
    {GPIOD, GPIO_PIN_11, 0U, false}
};

/* Returns true when the debounced state just changed. */
static bool prvUpdateInput(Input_t *in)
{
    const bool raw = (HAL_GPIO_ReadPin(in->port, in->pin) == GPIO_PIN_RESET);
    bool changed = false;

    if (raw == in->pressed)
    {
        in->count = 0U;
    }
    else
    {
        in->count++;
        if (in->count >= DEBOUNCE_SAMPLES)
        {
            in->pressed = raw;
            in->count   = 0U;
            changed     = true;
        }
    }
    return changed;
}

/* Returns throttle in percent, or the previous value if the conversion fails. */
static uint8_t prvReadThrottle(ADC_HandleTypeDef *hadc, uint8_t previous)
{
    uint8_t  result = previous;
    uint32_t raw;

    if (HAL_ADC_Start(hadc) == HAL_OK)
    {
        if (HAL_ADC_PollForConversion(hadc, ADC_TIMEOUT_MS) == HAL_OK)
        {
            raw = HAL_ADC_GetValue(hadc);
            if (raw > ADC_MAX)
            {
                raw = ADC_MAX;
            }
            result = (uint8_t)((raw * THROTTLE_MAX) / ADC_MAX);
        }
        (void)HAL_ADC_Stop(hadc);
    }
    return result;
}

void AppSensor_Run(ADC_HandleTypeDef *hadc)
{
    uint32_t next   = osKernelGetTickCount();
    uint32_t period = App_MsToTicks(SENSOR_PERIOD_MS);
    uint8_t  throttle = 0U;
    uint8_t  doors;
    bool     upChanged;
    bool     downChanged;

    if (hadc != NULL)
    {
        for (;;)
        {
            next += period;
            if (osDelayUntil(next) != osOK)
            {
                next = osKernelGetTickCount();   /* we were late: resynchronise */
            }

            throttle = prvReadThrottle(hadc, throttle);

            (void)prvUpdateInput(&sInputs[IN_DOOR_1]);
            (void)prvUpdateInput(&sInputs[IN_DOOR_2]);
            upChanged   = prvUpdateInput(&sInputs[IN_WIN_UP]);
            downChanged = prvUpdateInput(&sInputs[IN_WIN_DOWN]);

            doors = 0U;
            if (sInputs[IN_DOOR_1].pressed)
            {
                doors = (uint8_t)(doors | DOOR_FL);
            }
            if (sInputs[IN_DOOR_2].pressed)
            {
                doors = (uint8_t)(doors | DOOR_FR);
            }

            (void)SigDB_SetInputs(throttle, doors);

            /* A press (not a release) becomes a window command. */
            if (upChanged && sInputs[IN_WIN_UP].pressed)
            {
                (void)SigDB_SetDriverCmd((uint8_t)CMD_WINDOW_UP);
            }
            else if (downChanged && sInputs[IN_WIN_DOWN].pressed)
            {
                (void)SigDB_SetDriverCmd((uint8_t)CMD_WINDOW_DOWN);
            }
            else
            {
                /* no new command */
            }
        }
    }
}