/* DisplayTask (100 ms): the ONLY task that touches the LCD.
 * Copy the Signal DB under the mutex, release it, then draw.
 * Frame older than 3 x 20 ms (or nothing received yet) -> "ECU LOST". */
#include <string.h>
#include "app_config.h"
#include "signal_db.h"
#include "lcd_i2c.h"
#include "num_text.h"
#include "app_display.h"

static StaticTask_t s_tcb;
static StackType_t  s_stack[APP_STACK_DISPLAY];

static char s_line[2][LCD_COLS];
static char s_prev[2][LCD_COLS];
static bool s_prevValid = false;

static const char *const MODE_TXT[3] = { "OFF", "IGN", "RUN" };
static const char *const WIN_TXT[4]  = { "STP", "UP ", "DWN", "OBS" };

static void Clear(char *line)
{
    (void)memset(line, (int)' ', LCD_COLS);
}

static void PutStr(char *dst, const char *src)
{
    (void)memcpy(dst, src, strlen(src));
}

static void ComposeLost(void)
{
    Clear(s_line[0]);
    Clear(s_line[1]);
    PutStr(s_line[0], "** ECU LOST **");
    PutStr(s_line[1], "No CAN data");
}

static void ComposeLive(const SignalDb_t *s)
{
    Clear(s_line[0]);
    Clear(s_line[1]);

    /* line 0: THR:075% M:RUN */
    PutStr(&s_line[0][0], "THR:");
    NumText_Dec3(&s_line[0][4], s->throttle);
    s_line[0][7] = '%';
    PutStr(&s_line[0][9], "M:");
    PutStr(&s_line[0][11], MODE_TXT[s->mode]);

    /* line 1: D:1010 UP  L:CH   (doors FL FR RL RR, window, courtesy, head light) */
    PutStr(&s_line[1][0], "D:");
    NumText_Bits4(&s_line[1][2], s->doors);
    PutStr(&s_line[1][7], WIN_TXT[s->window]);
    PutStr(&s_line[1][11], "L:");
    s_line[1][13] = ((s->lights & LIGHT_COURTESY) != 0U) ? 'C' : '-';
    s_line[1][14] = ((s->lights & LIGHT_HEAD) != 0U) ? 'H' : '-';
}

static void Refresh(void)
{
    uint8_t row;

    for (row = 0U; row < 2U; row++)
    {
        if ((!s_prevValid) || (memcmp(s_line[row], s_prev[row], LCD_COLS) != 0))
        {
            if (LcdI2c_WriteLine(row, s_line[row]))
            {
                (void)memcpy(s_prev[row], s_line[row], LCD_COLS);
            }
        }
    }
    s_prevValid = true;
}

static void DisplayTask(void *arg)
{
    TickType_t last = xTaskGetTickCount();
    SignalDb_t snap;

    (void)arg;
    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(DISPLAY_PERIOD_MS));
        if (SignalDb_Snapshot(&snap))
        {
            if (SignalDb_IsEcuAlive(&snap, (uint32_t)xTaskGetTickCount()))
            {
                ComposeLive(&snap);
            }
            else
            {
                ComposeLost();
            }
            Refresh();
        }
    }
}

bool AppDisplay_Start(void)
{
    bool ok = LcdI2c_Init();
    TaskHandle_t h = NULL;

    if (!ok)
    {
        Serial.println("LCD init failed (wrong I2C address or wiring?)");
    }
    h = xTaskCreateStaticPinnedToCore(DisplayTask, "DisplayTask", APP_STACK_DISPLAY, NULL,
                                      APP_PRIO_DISPLAY, s_stack, &s_tcb, APP_CORE);
    return (h != NULL);
}
