/*
 * Reports distance-sensor events to the application.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>

/**
 * Start monitoring the distance sensor's event signal.
 *
 * Call this during startup before checking for events. After initialization,
 * the application can use vl6180_event() to see whether the sensor reported
 * new activity.
 */
void interrupts_init(void);

/**
 * Check whether the distance sensor has reported activity since the last
 * check.
 *
 * Reading the result also clears the notification. If several sensor events
 * arrived before this function was called, they are reported as one event.
 *
 * @return true if new sensor activity was reported; false otherwise.
 */
bool vl6180_event(void);

/**
 * Read the current state of the distance sensor's event signal.
 *
 * @return 0 when the signal is active, or 1 when it is inactive.
 */
uint8_t vl6180_int_pin_level(void);
