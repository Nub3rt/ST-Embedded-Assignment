/*
 * Chooses where an item should go and when its diverter should act.
 */
#pragma once
#include <stdint.h>
#include "app/sense.h"

/**
 * Possible routing results for a classified item.
 *
 * POS1, POS2, and POS3 identify the three diverters. PASS_THROUGH means that
 * no diverter should be used.
 */
typedef enum { POS1, POS2, POS3, PASS_THROUGH } TargetPosition;

/**
 * Start a new scheduling run with no pending items.
 *
 * Previously scheduled actuations are discarded. The configured belt speed,
 * minimum spacing, and per-minute limit remain unchanged.
 */
void decide_init(void);

/**
 * Set the shortest allowed time between two diverter movements.
 *
 * A value of zero means that no spacing limit is used. If two items become
 * ready too close together, the later item waits until this time has passed.
 *
 * @param ms Minimum spacing in milliseconds.
 */
void decide_set_min_spacing_ms(uint16_t ms);

/**
 * Limit how many items may be diverted in one minute.
 *
 * A value of zero means that no per-minute limit is used. Items above the
 * limit are rejected by decide_schedule().
 *
 * @param bpm Maximum scheduled diversions per minute.
 */
void decide_set_max_blocks_per_min(uint8_t bpm);

/**
 * Set the belt speed used to calculate item lengths and diverter timing.
 *
 * The value is in millimeters per second. A value of zero is ignored, so the
 * previous speed remains active.
 *
 * @param v Belt speed in millimeters per second.
 */
void decide_set_belt_mm_per_s(uint16_t v);

/** @return The belt speed currently used, in millimeters per second. */
uint16_t decide_get_belt_mm_per_s(void);

/**
 * Decide whether an item should be diverted and choose its diverter.
 *
 * Small red, green, and blue items map to POS1, POS2, and POS3 respectively.
 * Non-small, other-colored, or unsupported items map to PASS_THROUGH.
 *
 * @param color Item color.
 * @param cls Item size category.
 * @return POS1 for a small red item, POS2 for a small green item, POS3 for a
 *         small blue item, or PASS_THROUGH for every other combination.
 */
TargetPosition decide_route(Color color, LengthClass cls);

/**
 * Ask the system to divert an item later on the belt.
 *
 * For a valid diverter, the function calculates when the item should reach it
 * and stores the request. The request is refused when PASS_THROUGH is used,
 * the settings are invalid, the one-minute limit has been reached, or there
 * is no room for another pending item. A refused request will not move a
 * diverter.
 *
 * @param pos Target diverter position. PASS_THROUGH is not accepted.
 * @param detect_ms Reference timestamp for the item, in milliseconds. The
 *                  caller currently supplies the session's last sensor-event
 *                  timestamp.
 * @param evt_id Number used to identify this item in runtime logs.
 * @return true if the diversion request was accepted; false if it was refused.
 */
bool decide_schedule(TargetPosition pos, uint32_t detect_ms, uint16_t evt_id);

/**
 * Check whether a pending diversion is ready and perform it if possible.
 *
 * At most one diverter moves per call. If nothing is ready, or the minimum
 * spacing since the previous movement has not passed, nothing changes.
 * Pending items can therefore be moved later than their calculated time.
 *
 * @param now_ms Current monotonic time in milliseconds.
 */
void decide_tick(uint32_t now_ms);

/**
 * Read the planned movement time of the most recently accepted diversion.
 *
 * @return Planned time in milliseconds, or zero if no diversion has been
 *         accepted since decide_init().
 */
uint32_t decide_last_due_ms(void);
