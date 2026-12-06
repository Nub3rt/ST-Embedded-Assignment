/*
 * Controls the diverter servos, indicator lights, and item counters.
 */
#pragma once
#include <stdint.h>
#include "app/decide.h" // for TargetPosition

/**
 * Puts the actuators and indicator lights into their starting state.
 *
 * After this call, all diverters are centered, the presence light is off, and
 * the two color-sensor lights are on. A test can verify these initial output
 * states before any item is processed.
 */
void actuate_init(void);

/**
 * Moves one diverter so that it can push an item away from the main belt path.
 *
 * POS1, POS2, and POS3 control their corresponding diverters. The selected
 * diverter moves to its deflection position immediately and is expected to
 * return to center after the configured dwell time when actuate_tick() is
 * called. PASS_THROUGH does not represent a physical diverter and must not be
 * used as a target.
 *
 * @param pos Diverter position to actuate (POS1, POS2, or POS3).
 */
void actuate_fire(TargetPosition pos);

/**
 * Return all diverters to their neutral positions.
 *
 * Any currently active deflections are cancelled. The conveyor motor keeps
 * running and the item counters keep their current values.
 */
void actuate_stop_all(void);

/**
 * Update the diverters according to the current time.
 *
 * Pass the current millisecond time. A diverter that has been deflected for
 * at least the configured dwell time is returned to center. Calling this
 * before that time has passed leaves the diverter deflected.
 *
 * @param now_ms Current time in milliseconds.
 */
void actuate_tick(uint32_t now_ms);

/**
 * Number of items recorded in each processing category.
 *
 * `total` counts completed sensing sessions. `diverted` and `passed` describe
 * the routing outcome; `fault` counts ambiguous sessions. The color fields
 * count non-ambiguous classifications and are independent of the routing
 * outcome.
 */
typedef struct {
	uint32_t total;
	uint32_t diverted;
	uint32_t passed;
	uint32_t fault;
	uint32_t red;
	uint32_t green;
	uint32_t blue;
	uint32_t other;
} Counters;

/**
 * Reset the color, routing and fault counters to zero.
 */
void counters_reset(void);

/** Record one detected item. */
void counters_inc_total(void);

/** Record one item that was diverted. */
void counters_inc_diverted(void);

/** Record one item that passed through without diversion. */
void counters_inc_passed(void);

/** Record one item or event treated as a fault. */
void counters_inc_fault(void);

/**
 * Reads the current item counters.
 *
 * The returned pointer refers to the live counters, so later counter updates
 * can change the values seen through it. The pointer is not NULL during
 * normal operation.
 */
const Counters* counters_get(void);

/** Record one item classified as red. */
void counters_inc_red(void);

/** Record one item classified as green. */
void counters_inc_green(void);

/** Record one item classified as blue. */
void counters_inc_blue(void);

/** Record one item classified as other or unknown. */
void counters_inc_other(void);
