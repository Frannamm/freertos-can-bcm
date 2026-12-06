/*
 * app_control.h
 * ControlTask body: mode, window and courtesy light logic.
 */

#ifndef APP_CONTROL_H
#define APP_CONTROL_H

#include "cmsis_os2.h"

/* Runs forever (20 ms period). Returns at once if a handle is NULL. */
void AppControl_Run(osTimerId_t courtesyTimer, osEventFlagsId_t events);

#endif /* APP_CONTROL_H */
