/*
 * ESP32 dashboard node (Node 2) - CAN-linked body control, FreeRTOS.
 * Board: ESP32 Dev Module, Arduino-ESP32 core 3.x.
 * Tasks: CanRxTask (6), UiTask (4), DisplayTask (3), optional FakeStm32 (5).
 */
#include "app_config.h"
#include "signal_db.h"
#include "can_driver.h"
#include "lcd_i2c.h"
#include "app_can_rx.h"
#include "app_ui.h"
#include "app_display.h"
#include "app_fake_stm32.h"

static void Halt(const char *msg)
{
    Serial.println(msg);
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000U));
    }
}

void setup()
{
    Serial.begin(115200);
    delay(300);
    Serial.println("ESP32 dashboard node starting");

    if (!SignalDb_Init())  { Halt("Signal DB init failed"); }
    if (!CanDriver_Init()) { Halt("CAN driver init failed"); }
#if (APP_ENABLE_RX != 0)
    if (!AppCanRx_Start()) { Halt("CanRxTask creation failed"); }
#endif
#if (APP_ENABLE_UI != 0)
    if (!AppUi_Start())    { Halt("UiTask creation failed"); }
#endif
#if (APP_ENABLE_DISPLAY != 0)
    if (!AppDisplay_Start()) { Halt("DisplayTask creation failed"); }
#endif
#if (APP_FAKE_STM32 != 0)
    if (!AppFake_Start())  { Halt("Fake sender creation failed"); }
#endif
    Serial.println("All tasks started");
}

void loop()
{
    vTaskDelay(pdMS_TO_TICKS(1000U));   /* all the work is done in the tasks */
}
