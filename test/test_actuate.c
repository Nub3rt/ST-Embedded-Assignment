#include "unity.h"
#include "app/actuate.h"
#include "drivers/servo.h"
#include "hal/gpio.h"
#include "hal/timers.h"
#include "platform/config.h"
#include "platform/pins.h"

#include <string.h>

enum { CHANNELS = 3, CENTER_US = 1500, PUSH_US = 1700 };

// Host-side spies record writes, not just final positions: an unexpected
// deflection followed by a center command must not look like "no movement".
static struct { unsigned writes; uint16_t pulse; } servo[CHANNELS];
static struct { bool configured, written; GpioMode mode; GpioLevel level; } gpio[PIN_A5 + 1];
static uint32_t now_ms;

void servo_set_pulse_us(uint8_t idx, uint16_t us) {
    TEST_ASSERT_TRUE(idx < CHANNELS);
    servo[idx].writes++;
    servo[idx].pulse = us;
}

uint32_t millis(void) { return now_ms; }

void gpio_pin_mode(GpioPin pin, GpioMode mode) {
    TEST_ASSERT_TRUE((unsigned)pin <= PIN_A5);
    gpio[pin].configured = true;
    gpio[pin].mode = mode;
}

void gpio_write(GpioPin pin, GpioLevel level) {
    TEST_ASSERT_TRUE((unsigned)pin <= PIN_A5);
    gpio[pin].written = true;
    gpio[pin].level = level;
}

void setUp(void) {
    now_ms = 100;
    actuate_stop_all(); // Disarm deadlines left by the preceding case.
    memset(servo, 0, sizeof servo);
    memset(gpio, 0, sizeof gpio);
}

void tearDown(void) {}

static void check_led(GpioPin pin, GpioLevel level) {
    TEST_ASSERT_TRUE(gpio[pin].configured);
    TEST_ASSERT_EQUAL(GPIO_OUTPUT, gpio[pin].mode);
    TEST_ASSERT_TRUE(gpio[pin].written);
    TEST_ASSERT_EQUAL(level, gpio[pin].level);
}

static void check_servo(unsigned channel, unsigned writes, uint16_t pulse) {
    TEST_ASSERT_EQUAL_UINT(writes, servo[channel].writes);
    TEST_ASSERT_EQUAL_UINT16(pulse, servo[channel].pulse);
}

static void check_no_movement(void) {
    for (unsigned i = 0; i < CHANNELS; i++) {
        TEST_ASSERT_EQUAL_UINT(0, servo[i].writes);
    }
}

void test_UT01_init_sets_leds_and_centers_all_servos(void) {
    actuate_init();
    check_led(GPIO_PIN_PRESENCE_LED, GPIO_LOW);
    check_led(GPIO_PIN_LED_A, GPIO_HIGH);
    check_led(GPIO_PIN_LED_B, GPIO_HIGH);
    for (unsigned i = 0; i < CHANNELS; i++) {
        check_servo(i, 1, CENTER_US);
    }
}

static void check_selected_channel(TargetPosition position, unsigned selected) {
    actuate_fire(position);
    check_servo(selected, 1, PUSH_US);
    for (unsigned i = 0; i < CHANNELS; i++) {
        if (i != selected) {
            TEST_ASSERT_EQUAL_UINT(0, servo[i].writes);
        }
    }
}

void test_UT02_pos1_moves_only_channel_zero(void) { check_selected_channel(POS1, 0); }
void test_UT03_pos2_moves_only_channel_one(void) { check_selected_channel(POS2, 1); }
void test_UT04_pos3_moves_only_channel_two(void) { check_selected_channel(POS3, 2); }

static void check_invalid_target(TargetPosition position) {
    actuate_fire(position);
    check_no_movement();
    actuate_tick(now_ms + SERVO_DWELL_MS);
    check_no_movement();
}

void test_UT05_pass_through_does_not_move_a_servo(void) { check_invalid_target(PASS_THROUGH); }
void test_UT06_unknown_target_does_not_move_a_servo(void) { check_invalid_target((TargetPosition)7); }

void test_UT07_stays_deflected_until_deadline(void) {
    actuate_fire(POS1);
    actuate_tick(now_ms + SERVO_DWELL_MS - 1);
    check_servo(0, 1, PUSH_US);
}

void test_UT08_centers_at_deadline_only_once(void) {
    actuate_fire(POS1);
    actuate_tick(now_ms + SERVO_DWELL_MS);
    check_servo(0, 2, CENTER_US);
    actuate_tick(now_ms + SERVO_DWELL_MS + 1);
    check_servo(0, 2, CENTER_US);
}

void test_UT09_dwell_crossing_timer_rollover(void) {
    now_ms = UINT32_MAX - 10;
    uint32_t deadline = now_ms + SERVO_DWELL_MS;
    actuate_fire(POS1);
    actuate_tick(UINT32_MAX);
    check_servo(0, 1, PUSH_US);
    actuate_tick(deadline - 1);
    check_servo(0, 1, PUSH_US);
    actuate_tick(deadline);
    check_servo(0, 2, CENTER_US);
}

static void increment_each_counter(void) {
    counters_inc_total();
    counters_inc_diverted();
    counters_inc_passed();
    counters_inc_fault();
    counters_inc_red();
    counters_inc_green();
    counters_inc_blue();
    counters_inc_other();
}

static void check_counters(Counters expected) {
    const Counters *actual = counters_get();
    TEST_ASSERT_NOT_NULL(actual);
    TEST_ASSERT_EQUAL_UINT32(expected.total, actual->total);
    TEST_ASSERT_EQUAL_UINT32(expected.diverted, actual->diverted);
    TEST_ASSERT_EQUAL_UINT32(expected.passed, actual->passed);
    TEST_ASSERT_EQUAL_UINT32(expected.fault, actual->fault);
    TEST_ASSERT_EQUAL_UINT32(expected.red, actual->red);
    TEST_ASSERT_EQUAL_UINT32(expected.green, actual->green);
    TEST_ASSERT_EQUAL_UINT32(expected.blue, actual->blue);
    TEST_ASSERT_EQUAL_UINT32(expected.other, actual->other);
}

void test_UT10_stop_centers_all_cancels_deadlines_and_preserves_counters(void) {
    increment_each_counter();
    Counters before = *counters_get();
    actuate_fire(POS1);
    actuate_fire(POS3);
    actuate_stop_all();
    check_servo(0, 2, CENTER_US);
    check_servo(1, 1, CENTER_US);
    check_servo(2, 2, CENTER_US);
    actuate_tick(now_ms + SERVO_DWELL_MS);
    check_servo(0, 2, CENTER_US);
    check_servo(1, 1, CENTER_US);
    check_servo(2, 2, CENTER_US);
    check_counters(before);
}

void test_refiring_one_servo_restarts_only_its_dwell(void) {
    actuate_fire(POS1);
    actuate_fire(POS2);
    now_ms += 10;
    actuate_fire(POS1);
    actuate_tick(now_ms + SERVO_DWELL_MS - 10);
    check_servo(0, 2, PUSH_US);
    check_servo(1, 2, CENTER_US);
    actuate_tick(now_ms + SERVO_DWELL_MS);
    check_servo(0, 3, CENTER_US);
    check_servo(1, 2, CENTER_US);
}

void test_tick_after_two_deadlines_centers_both_overdue_servos(void) {
    actuate_fire(POS1);
    now_ms += 10;
    actuate_fire(POS3);
    actuate_tick(now_ms + SERVO_DWELL_MS + 50);
    check_servo(0, 2, CENTER_US);
    check_servo(2, 2, CENTER_US);
    TEST_ASSERT_EQUAL_UINT(0, servo[1].writes);
}

void test_deadline_exactly_at_zero_is_not_an_idle_channel(void) {
    now_ms = UINT32_MAX - SERVO_DWELL_MS + 1;
    actuate_fire(POS3);
    actuate_tick(UINT32_MAX);
    check_servo(2, 1, PUSH_US);
    actuate_tick(0);
    check_servo(2, 2, CENTER_US);
}

void test_UT38_increment_total_changes_only_total(void) {
    Counters expected = *counters_get();
    expected.total++;
    counters_inc_total();
    check_counters(expected);
}

void test_UT38_increment_diverted_changes_only_diverted(void) {
    Counters expected = *counters_get();
    expected.diverted++;
    counters_inc_diverted();
    check_counters(expected);
}

void test_UT38_increment_passed_changes_only_passed(void) {
    Counters expected = *counters_get();
    expected.passed++;
    counters_inc_passed();
    check_counters(expected);
}

void test_UT38_increment_fault_changes_only_fault(void) {
    Counters expected = *counters_get();
    expected.fault++;
    counters_inc_fault();
    check_counters(expected);
}

void test_UT38_increment_red_changes_only_red(void) {
    Counters expected = *counters_get();
    expected.red++;
    counters_inc_red();
    check_counters(expected);
}

void test_UT38_increment_green_changes_only_green(void) {
    Counters expected = *counters_get();
    expected.green++;
    counters_inc_green();
    check_counters(expected);
}

void test_UT38_increment_blue_changes_only_blue(void) {
    Counters expected = *counters_get();
    expected.blue++;
    counters_inc_blue();
    check_counters(expected);
}

void test_UT38_increment_other_changes_only_other(void) {
    Counters expected = *counters_get();
    expected.other++;
    counters_inc_other();
    check_counters(expected);
}

void test_UT39_reset_clears_outcome_counters_but_preserves_color_totals(void) {
    increment_each_counter();
    Counters expected = *counters_get();
    expected.total = expected.diverted = expected.passed = expected.fault = 0;
    counters_reset();
    check_counters(expected);
}

void test_UT40_counter_pointer_reflects_subsequent_increments(void) {
    const Counters *live = counters_get();
    TEST_ASSERT_NOT_NULL(live);
    uint32_t before = live->total;
    counters_inc_total();
    TEST_ASSERT_EQUAL_UINT32(before + 1, live->total);
}
