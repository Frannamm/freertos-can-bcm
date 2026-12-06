/*
 * app_config.h - ESP32 node settings (Arduino-ESP32 core 3.x, FreeRTOS inside).
 * Higher priority number = higher priority. Stack sizes are in BYTES.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <Arduino.h>
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/twai.h"
#include "can_protocol.h"      /* copy of shared/can_protocol.h, keep identical */

/* ---- Pins (proposal) ---- */
#define PIN_TWAI_TX      GPIO_NUM_17
#define PIN_TWAI_RX      GPIO_NUM_16
#define PIN_I2C_SDA      21
#define PIN_I2C_SCL      22
#define LCD_I2C_ADDR     0x27U          /* try 0x3F if the LCD stays blank */
#define PIN_BTN_UP       32
#define PIN_BTN_DOWN     27
#define PIN_BTN_STOP     25
#define PIN_BTN_LIGHT    26

/* ---- Test switches ---- */
/* 1 = no-ack self-test: wire a jumper between GPIO17 and GPIO16, no bus needed.
 * 0 = normal mode: real bus (transceiver + 2 x 120 ohm + another node). */
#define APP_SELFTEST_MODE  1
#if (APP_SELFTEST_MODE != 0)
#define APP_TWAI_MODE      TWAI_MODE_NO_ACK
#else
#define APP_TWAI_MODE      TWAI_MODE_NORMAL
#endif

/* 1 = a task sends fake VEHICLE_STATUS frames (use with self-test). */
#define APP_FAKE_STM32     1
/* Fault injected by the fake sender:
 * 0 none, 1 bad CRC, 2 frozen counter, 3 counter jump, 4 throttle 120, 5 stops after 10 s */
#define APP_FAKE_FAULT     0

/* Enable tasks one by one while you test step by step. */
#define APP_ENABLE_RX       1
#define APP_ENABLE_UI       1
#define APP_ENABLE_DISPLAY  1

/* ---- Tasks ---- */
#define APP_PRIO_RX        6U
#define APP_PRIO_UI        4U
#define APP_PRIO_DISPLAY   3U
#define APP_PRIO_FAKE      5U
#define APP_STACK_RX       4096U
#define APP_STACK_UI       3072U
#define APP_STACK_DISPLAY  3072U
#define APP_STACK_FAKE     3072U
#define APP_CORE           1

#define UI_PERIOD_MS       20U
#define DISPLAY_PERIOD_MS  100U
#define HB_EVERY_N_CYCLES  5U           /* 5 x 20 ms = 100 ms */
#define DEBOUNCE_SAMPLES   2U

/* 1 tick must be 1 ms for the periods above (Arduino default is 1000 Hz). */
static_assert(portTICK_PERIOD_MS == 1, "FreeRTOS tick must be 1 ms");

#endif /* APP_CONFIG_H */
