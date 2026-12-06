/*
 * Detects items and produces their size and color information.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "drivers/apds9960.h"

/** Size category used when deciding whether to divert an item. */
typedef enum { LEN_SMALL, LEN_NOT_SMALL } LengthClass;

/** Estimated size of an item based on how long it was detected. */
typedef struct {
    uint32_t dwell_ms;
    uint16_t length_mm;
    LengthClass cls;
} LengthInfo;

/**
 * Start and end times recorded for one detected item.
 *
 * Times are milliseconds. `present` is non-zero while the item is considered
 * present, and zero after the detection is complete. The end time is the last
 * sensor event used by the current detection method.
 */
typedef struct {
    uint8_t present;
    uint32_t t_enter_ms;
    uint32_t t_exit_ms;
} DetectEvent;

/**
 * All available information about one completed item detection.
 *
 * `ambiguous` is non-zero when the color result should not be trusted for
 * routing. The color field may still contain a color value in that case.
 */
typedef struct {
    DetectEvent ev;
    LengthInfo length;
    Color color;
    uint8_t ambiguous;
} SenseResult;

/**
 * Prepare the item detector and color sensor for use.
 *
 * This clears any previous partial detection. It must be called before using
 * sense_poll().
 */
void sense_init(void);

/**
 * Check for item activity and return a result when one item is complete.
 *
 * Repeated calls monitor the distance sensor. A detected item starts a
 * measurement; color samples are collected while it is present. When the
 * sensor has been quiet for the configured timeout, the item is considered
 * complete and its estimated size and color are written to out.
 *
 * @param out Where to write the completed result. The caller should provide a
 *            valid pointer when it expects a result.
 * @return Non-zero when a complete item result was written; zero when the
 *         detector is still waiting or measuring an item.
 */
int sense_poll(SenseResult* out);
