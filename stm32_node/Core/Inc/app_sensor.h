/*
 * app_sensor.h
 * SensorTask body: potentiometer, door switches and window buttons.
 */

#ifndef APP_SENSOR_H
#define APP_SENSOR_H

#include "stm32f4xx_hal.h"

/* Runs forever (10 ms period). Returns at once if hadc is NULL. */
void AppSensor_Run(ADC_HandleTypeDef *hadc);

#endif /* APP_SENSOR_H */