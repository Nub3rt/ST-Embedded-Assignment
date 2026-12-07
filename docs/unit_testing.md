# Unit testing observations

## Sense

### First run

```
👟 Executing
------------
Running test_sense.out...
test_sense.c:118:test_UT25_idle_keeps_led_off_and_does_not_read_color:PASS
test_sense.c:125:test_UT26_event_lights_presence_led_without_completing:PASS
test_sense.c:142:test_UT27_quiet_timeout_is_measured_from_last_event:FAIL: Expected 0 Was 1
test_sense.c:148:test_UT28_49_mm_is_small:FAIL: Expected 49 Was 0
test_sense.c:153:test_UT28_50_mm_is_not_small:PASS
test_sense.c:148:test_UT28_51_mm_is_not_small:FAIL: Expected 51 Was 50
test_sense.c:159:test_UT29_held_object_does_not_wrap_to_a_short_length:FAIL: Expected 1 Was 0
test_sense.c:163:test_UT30_two_objects_one_second_apart_are_separate_sessions:PASS
test_sense.c:192:test_UT31_red_brick:PASS
test_sense.c:195:test_UT31_green_brick:PASS
test_sense.c:198:test_UT31_blue_brick:PASS
test_sense.c:201:test_UT31_neutral_brick:PASS
test_sense.c:205:test_UT32_clear_below_50_is_ambiguous:PASS
test_sense.c:211:test_clear_at_50_is_not_ambiguous:PASS
test_sense.c:217:test_UT33_null_output_on_completion_leaves_detector_idle:PASS
test_sense.c:224:test_UT34_reinit_discards_partial_session:PASS
test_sense.c:234:test_active_low_pin_recovers_a_missed_event:PASS
test_sense.c:244:test_no_color_sample_before_next_measurement_period:PASS
```

### Errors and fixes

- `test_UT27_quiet_timeout_is_measured_from_last_event`: `f795f39` "fix: Turn off presence light after object passed"
- other failures: in `compute_length`, the original calculation
  ```uint32_t mm = (dwell / 1000U) * (uint32_t)belt;```
  cuts off the subseconds with dividing first.

  `cdbb929` "fix: Correct lenght calculation"

> All tests pass

## Decide

### First run

```
👟 Executing
------------
test_decide.c:26:test_UT11_small_color_routes:PASS
test_decide.c:34:test_UT11_non_small_color_routes:FAIL: Expected 3 Was 0
test_decide.c:40:test_UT12_invalid_color_passes:PASS
test_decide.c:44:test_UT13_zero_speed_preserves_previous_setting:PASS
test_decide.c:58:test_UT14_position_one_due:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:59:test_UT14_position_two_due:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:60:test_UT14_position_three_due:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:62:test_UT15_pass_through_is_rejected_without_changing_last_due:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:69:test_UT16_queue_refuses_only_after_capacity_and_reuses_freed_slot:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:89:test_UT17_sixteenth_request_waits_for_minute_boundary:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:98:test_UT18_zero_limit_allows_more_than_fifteen_in_one_minute:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:103:test_UT19_wrapped_due_time_does_not_fire_before_rollover:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:110:test_UT20_not_due_one_millisecond_early:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:115:test_UT21_due_item_fires_once_only:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:121:test_UT22_equal_deadlines_fire_one_per_tick_without_spacing:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:132:test_UT23_spacing_is_measured_from_actual_fire_time:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:141:test_UT24_init_clears_queue_but_preserves_configuration:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:160:test_advance_never_schedules_before_detection:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:165:test_earliest_overdue_item_fires_even_if_enqueued_second:FAIL:Function log_schedule_reject:Called more times than expected.
test_decide.c:172:test_speed_change_affects_new_requests_not_pending_ones:FAIL:Function log_schedule_reject:Called more times than expected.
```

### Errors and fixes

- `test_UT11_non_small_color_routes`: `3accbc7` "fix: Examine length of object too in decide_route"
- `UT14-UT18`: `355a7a6` "fix: Change comparison in decide_schedule to `eq` instead of `ne`"
- `UT20-UT24`: `4c7fc8a` "fix: Fix conditional minimumsearch check in decide_tick"
- `UT19`: `29f2a90` "fix: Change comparison in decide_tick so that it still works in case the deadline wraps"
- deadline at `UINT32_MAX` and rollover `0`:
  - `ecd73dd` "fix: Add flag to distinguish between 'never fired' and 'fired at tick zero'" 
  - `3b1c4ac` "fix: Schedule by oldest ready item"

## Actuate

### First run

```
👟 Executing
------------
Running test_actuate.out...
test_actuate.c:66:test_UT01_init_sets_leds_and_centers_all_servos:PASS
test_actuate.c:86:test_UT02_pos1_moves_only_channel_zero:PASS
test_actuate.c:87:test_UT03_pos2_moves_only_channel_one:PASS
test_actuate.c:88:test_UT04_pos3_moves_only_channel_two:PASS
test_actuate.c:62:test_UT05_pass_through_does_not_move_a_servo:FAIL: Expected 0 Was 1
test_actuate.c:62:test_UT06_unknown_target_does_not_move_a_servo:FAIL: Expected 0 Was 1
test_actuate.c:100:test_UT07_stays_deflected_until_deadline:PASS
test_actuate.c:106:test_UT08_centers_at_deadline_only_once:PASS
test_actuate.c:56:test_UT09_dwell_crossing_timer_rollover:FAIL: Expected 1 Was 2
test_actuate.c:150:test_UT10_stop_centers_all_cancels_deadlines_and_preserves_counters:PASS
test_actuate.c:166:test_refiring_one_servo_restarts_only_its_dwell:PASS
test_actuate.c:179:test_tick_after_two_deadlines_centers_both_overdue_servos:PASS
test_actuate.c:56:test_deadline_exactly_at_zero_is_not_an_idle_channel:FAIL: Expected 2 Was 1
test_actuate.c:198:test_UT38_increment_total_changes_only_total:PASS
test_actuate.c:205:test_UT38_increment_diverted_changes_only_diverted:PASS
test_actuate.c:212:test_UT38_increment_passed_changes_only_passed:PASS
test_actuate.c:219:test_UT38_increment_fault_changes_only_fault:PASS
test_actuate.c:144:test_UT38_increment_red_changes_only_red:FAIL: Expected 3 Was 2
test_actuate.c:144:test_UT38_increment_green_changes_only_green:FAIL: Expected 2 Was 3
test_actuate.c:240:test_UT38_increment_blue_changes_only_blue:PASS
test_actuate.c:144:test_UT38_increment_other_changes_only_other:FAIL: Expected 3 Was 4
test_actuate.c:254:test_UT39_reset_clears_outcome_counters_but_preserves_color_totals:PASS
test_actuate.c:262:test_UT40_counter_pointer_reflects_subsequent_increments:PASS
```

### Errors and fixes

- `UT5, UT6`: `7405953` "fix: Return from actuate_fire if position is pass throught or unknown"
- `UT9`: `f9eae2e` "fix: Track active status separately, and use signed comparison insead"
- `U38`: `9135e25` "fix: Increment correct color counters"

> All tests pass

# Code coverage

```
---------------------------
GCOV: CODE COVERAGE SUMMARY
---------------------------

test/test_actuate
-----------------
actuate.c | Lines executed:100.00% of 57
actuate.c | Branches executed:100.00% of 10
actuate.c | Taken at least once:100.00% of 10
actuate.c | Calls executed:100.00% of 13
actuate.c | Lines executed:100.00% of 57

test/test_decide
----------------
decide.c | Lines executed:96.34% of 82
decide.c | Branches executed:100.00% of 54
decide.c | Taken at least once:94.44% of 54
decide.c | Calls executed:88.89% of 9
decide.c | Lines executed:96.34% of 82

test/test_sense
---------------
sense.c | Lines executed:97.22% of 108
sense.c | Branches executed:100.00% of 32
sense.c | Taken at least once:87.50% of 32
sense.c | Calls executed:96.43% of 28
sense.c | Lines executed:97.22% of 108
```

# Submission for 'Check before system testing'

>We found the following issues:
>- Presence light wasn't turned off after object passed.
>- In `compute_length`, the lenght calculation would cut the subseconds with the division. CRITICAL
>- In `decide_route`, length of object wasn't examined. CRITICAL
>- In `decide_schedule`, fix `ne` to `eq` comparison. CRITICAL
>- In `decide`, multiple fixes to handle wrapping of time.
>- In `actuate_fire`, return if actuating is not needed (pass through or unknown). CRITICAL
>- In `actuate`, fixes to handle wrapping of time.
>- In `actuate`, increment the correct color counters.
