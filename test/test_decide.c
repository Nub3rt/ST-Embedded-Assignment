#include "unity.h"
#include "app/decide.h"
#include "platform/config.h"
#include "mock_actuate.h"
#include "mock_log.h"

static void fire_at(uint32_t now, TargetPosition pos, uint16_t id) {
    actuate_fire_Expect(pos);
    log_actuate_Expect(now, pos, id);
    decide_tick(now);
    mock_actuate_Verify();
    mock_log_Verify();
}


void setUp(void) {
    decide_init();
    decide_set_max_blocks_per_min(0);
    decide_set_min_spacing_ms(0);
    decide_set_belt_mm_per_s(100);
}

void tearDown(void) {}


void test_UT11_small_color_routes(void) {
    TEST_ASSERT_EQUAL(POS1, decide_route(COLOR_RED, LEN_SMALL));
    TEST_ASSERT_EQUAL(POS2, decide_route(COLOR_GREEN, LEN_SMALL));
    TEST_ASSERT_EQUAL(POS3, decide_route(COLOR_BLUE, LEN_SMALL));
    TEST_ASSERT_EQUAL(PASS_THROUGH, decide_route(COLOR_OTHER, LEN_SMALL));
}

void test_UT11_non_small_color_routes(void) {
    TEST_ASSERT_EQUAL(PASS_THROUGH, decide_route(COLOR_RED, LEN_NOT_SMALL));
    TEST_ASSERT_EQUAL(PASS_THROUGH, decide_route(COLOR_GREEN, LEN_NOT_SMALL));
    TEST_ASSERT_EQUAL(PASS_THROUGH, decide_route(COLOR_BLUE, LEN_NOT_SMALL));
    TEST_ASSERT_EQUAL(PASS_THROUGH, decide_route(COLOR_OTHER, LEN_NOT_SMALL));
}

void test_UT12_invalid_color_passes(void) {
    TEST_ASSERT_EQUAL(PASS_THROUGH, decide_route((Color)99, LEN_SMALL));
}

void test_UT13_zero_speed_preserves_previous_setting(void) {
    decide_set_belt_mm_per_s(80);
    decide_set_belt_mm_per_s(0);
    TEST_ASSERT_EQUAL_UINT16(80, decide_get_belt_mm_per_s());
}

// At 100 mm/s, the 120/240/360 mm journeys take 1200/2400/3600 ms.
// The configured 500 ms advance makes the expected delays 700/1900/3100 ms.
static void schedule_at(TargetPosition pos, uint32_t detected, uint16_t id, uint32_t due) {
    log_schedule_Expect(detected, pos, due, id);
    TEST_ASSERT_TRUE(decide_schedule(pos, detected, id));
    TEST_ASSERT_EQUAL_UINT32(due, decide_last_due_ms());
}

void test_UT14_position_one_due(void) { schedule_at(POS1, 1000, 1, 1700); }
void test_UT14_position_two_due(void) { schedule_at(POS2, 1000, 2, 2900); }
void test_UT14_position_three_due(void) { schedule_at(POS3, 1000, 3, 4100); }

void test_UT15_pass_through_is_rejected_without_changing_last_due(void) {
    schedule_at(POS2, 1000, 1, 2900);
    log_schedule_reject_Expect(1050, 2, "pass-through");
    TEST_ASSERT_FALSE(decide_schedule(PASS_THROUGH, 1050, 2));
    TEST_ASSERT_EQUAL_UINT32(2900, decide_last_due_ms());
}

void test_UT16_queue_refuses_only_after_capacity_and_reuses_freed_slot(void) {
    for (uint16_t i = 0; i < SCHED_CAPACITY; i++) {
        schedule_at(POS1, 1000 + i, i, 1700 + i);
    }
    log_schedule_reject_Expect(1100, 100, "queue-full");
    TEST_ASSERT_FALSE(decide_schedule(POS2, 1100, 100));
    TEST_ASSERT_EQUAL_UINT32(1700 + SCHED_CAPACITY - 1, decide_last_due_ms());
    fire_at(1700, POS1, 0);
    schedule_at(POS2, 1701, 101, 3601);
}

// Drain each request: this measures throughput, not the four-slot queue.
static void divert_batch(uint32_t start, uint16_t count) {
    for (uint16_t id = 0; id < count; id++) {
        uint32_t detected = start + 1000U * id;
        schedule_at(POS1, detected, id, detected + 700);
        fire_at(detected + 700, POS1, id);
    }
}

void test_UT17_sixteenth_request_waits_for_minute_boundary(void) {
    const uint32_t start = 100000;
    decide_set_max_blocks_per_min(15);
    divert_batch(start, 15);
    log_schedule_reject_Expect(start + 59999, 15, "throughput");
    TEST_ASSERT_FALSE(decide_schedule(POS1, start + 59999, 15));
    schedule_at(POS1, start + 60000, 16, start + 60700);
}

void test_UT18_zero_limit_allows_more_than_fifteen_in_one_minute(void) {
    decide_set_max_blocks_per_min(0);
    divert_batch(1000, 16);
}

void test_UT19_wrapped_due_time_does_not_fire_before_rollover(void) {
    schedule_at(POS1, UINT32_MAX - 499, 7, 200);
    decide_tick(UINT32_MAX);
    decide_tick(199);
    fire_at(200, POS1, 7);
}

void test_UT20_not_due_one_millisecond_early(void) {
    schedule_at(POS1, 1000, 1, 1700);
    decide_tick(1699); // No actuator or log expectations.
}

void test_UT21_due_item_fires_once_only(void) {
    schedule_at(POS1, 1000, 1, 1700);
    fire_at(1700, POS1, 1);
    decide_tick(1700);
}

void test_UT22_equal_deadlines_fire_one_per_tick_without_spacing(void) {
    schedule_at(POS1, 1000, 1, 1700);
    schedule_at(POS1, 1000, 2, 1700);
    log_actuate_Ignore(); // Tie-breaking by event ID is not specified.
    for (unsigned i = 0; i < 2; i++) {
        actuate_fire_Expect(POS1);
        decide_tick(1700);
        mock_actuate_Verify();
    }
}

void test_UT23_spacing_is_measured_from_actual_fire_time(void) {
    decide_set_min_spacing_ms(500);
    schedule_at(POS1, 1000, 1, 1700);
    schedule_at(POS1, 1010, 2, 1710);
    fire_at(1800, POS1, 1);
    decide_tick(2299);
    fire_at(2300, POS1, 2);
}

void test_UT24_init_clears_queue_but_preserves_configuration(void) {
    decide_set_belt_mm_per_s(200);
    decide_set_min_spacing_ms(500);
    decide_set_max_blocks_per_min(2);
    schedule_at(POS1, 300000, 1, 300100);
    decide_init();
    TEST_ASSERT_EQUAL_UINT32(0, decide_last_due_ms());
    TEST_ASSERT_EQUAL_UINT16(200, decide_get_belt_mm_per_s());
    decide_tick(300100); // The pending pre-init event must be gone.
    // Use a fresh minute; the contract does not specify whether init resets quota usage.
    schedule_at(POS1, 360000, 2, 360100);
    schedule_at(POS1, 360010, 3, 360110);
    log_schedule_reject_Expect(360020, 4, "throughput");
    TEST_ASSERT_FALSE(decide_schedule(POS1, 360020, 4));
    fire_at(360100, POS1, 2);
    decide_tick(360599);
    fire_at(360600, POS1, 3);
}

void test_advance_never_schedules_before_detection(void) {
    decide_set_belt_mm_per_s(1000); // 120 ms of travel, but 500 ms advance.
    schedule_at(POS1, 1000, 1, 1000);
}

void test_earliest_overdue_item_fires_even_if_enqueued_second(void) {
    schedule_at(POS3, 1000, 1, 4100);
    schedule_at(POS1, 1100, 2, 1800);
    fire_at(4200, POS1, 2);
    fire_at(4201, POS3, 1);
}

void test_speed_change_affects_new_requests_not_pending_ones(void) {
    schedule_at(POS1, 1000, 1, 1700);
    decide_set_belt_mm_per_s(200);
    schedule_at(POS1, 1100, 2, 1200);
    fire_at(1200, POS1, 2);
    fire_at(1700, POS1, 1);
}

void test_oldest_due_item_can_have_deadline_at_uint32_max(void) {
    schedule_at(POS2, UINT32_MAX - 1890, 1, 9);
    schedule_at(POS1, UINT32_MAX - 700, 2, UINT32_MAX);
    fire_at(10, POS1, 2);
    fire_at(10, POS2, 1);
}

void test_spacing_survives_rollover_and_a_fire_at_time_zero(void) {
    decide_set_belt_mm_per_s(1000); // Advance clamps each deadline to detection.
    decide_set_min_spacing_ms(10);
    schedule_at(POS1, UINT32_MAX - 9, 1, UINT32_MAX - 9);
    fire_at(UINT32_MAX - 9, POS1, 1);
    schedule_at(POS2, UINT32_MAX - 8, 2, UINT32_MAX - 8);
    decide_tick(UINT32_MAX);
    fire_at(0, POS2, 2);
    schedule_at(POS3, 1, 3, 1);
    decide_tick(9);
    fire_at(10, POS3, 3);
}
