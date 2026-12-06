/* UiTask (20 ms): scan 4 buttons with debounce, send DRIVER_CMD on press,
 * send HEARTBEAT 0x7F1 every 5th cycle (100 ms). */
#include "app_config.h"
#include "can_driver.h"
#include "signal_db.h"
#include "app_ui.h"

#define NUM_BTN 4U

static const uint8_t s_pin[NUM_BTN] = { PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_STOP, PIN_BTN_LIGHT };
static const uint8_t s_cmd[NUM_BTN] = { (uint8_t)CMD_WINDOW_UP, (uint8_t)CMD_WINDOW_DOWN,
                                        (uint8_t)CMD_WINDOW_STOP, (uint8_t)CMD_LIGHT_TOGGLE };

static bool    s_stable[NUM_BTN];     /* debounced state, true = pressed */
static uint8_t s_same[NUM_BTN];       /* samples that differ from stable state */
static uint8_t s_cntCmd = 0U;         /* rolling counter of DRIVER_CMD */
static uint8_t s_cntHb  = 0U;         /* rolling counter of heartbeat  */

static StaticTask_t s_tcb;
static StackType_t  s_stack[APP_STACK_UI];

static void SendCommand(uint8_t cmd)
{
    uint8_t d[CAN_DLC_STD] = { 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U };

    d[0] = cmd;
    CanProto_Finalize(CANID_DRIVER_CMD, d, s_cntCmd);
    if (CanDriver_Send(CANID_DRIVER_CMD, d))
    {
        Serial.print("DRIVER_CMD sent: cmd=");
        Serial.print(cmd);
        Serial.print(" counter=");
        Serial.println(s_cntCmd);
        s_cntCmd = (uint8_t)((s_cntCmd + 1U) & CNT_MASK);
    }
}

static void SendHeartbeat(void)
{
    uint8_t d[CAN_DLC_STD] = { 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    SignalDb_t snap;
    uint8_t mode = (uint8_t)MODE_OFF;

    /* Mode byte: last known STM32 mode, or OFF when the ECU is lost (agree with team). */
    if (SignalDb_Snapshot(&snap))
    {
        if (SignalDb_IsEcuAlive(&snap, (uint32_t)xTaskGetTickCount()))
        {
            mode = snap.mode;
        }
    }
    d[0] = (uint8_t)NODE_ESP32;
    d[1] = mode;
    CanProto_Finalize(CANID_HEARTBEAT_ESP, d, s_cntHb);
    if (CanDriver_Send(CANID_HEARTBEAT_ESP, d))
    {
        s_cntHb = (uint8_t)((s_cntHb + 1U) & CNT_MASK);
    }
}

static void ScanButtons(void)
{
    uint8_t i;
    bool pressed;

    for (i = 0U; i < NUM_BTN; i++)
    {
        pressed = (digitalRead(s_pin[i]) == LOW);      /* buttons wired to GND */
        if (pressed != s_stable[i])
        {
            s_same[i]++;
            if (s_same[i] >= DEBOUNCE_SAMPLES)
            {
                s_stable[i] = pressed;
                s_same[i]   = 0U;
                if (pressed)
                {
                    SendCommand(s_cmd[i]);             /* one frame per press edge */
                }
            }
        }
        else
        {
            s_same[i] = 0U;
        }
    }
}

static void UiTask(void *arg)
{
    TickType_t last = xTaskGetTickCount();
    uint8_t cycle = 0U;
    uint8_t i;

    (void)arg;
    for (i = 0U; i < NUM_BTN; i++)
    {
        pinMode(s_pin[i], INPUT_PULLUP);
        s_stable[i] = false;
        s_same[i]   = 0U;
    }

    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(UI_PERIOD_MS));
        ScanButtons();
        cycle++;
        if (cycle >= HB_EVERY_N_CYCLES)
        {
            cycle = 0U;
            SendHeartbeat();
            CanDriver_CheckBus();
        }
    }
}

bool AppUi_Start(void)
{
    TaskHandle_t h = xTaskCreateStaticPinnedToCore(UiTask, "UiTask", APP_STACK_UI, NULL,
                                                   APP_PRIO_UI, s_stack, &s_tcb, APP_CORE);
    return (h != NULL);
}
