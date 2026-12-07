#include "unity.h"
#include "app/sense.h"
#include "mock_decide.h"
#include "platform/config.h"
#include "platform/pins.h"
#include "hal/gpio.h"

static uint32_t now_ms;
static bool event_pending, read_ok;
static uint8_t int_level;
static uint16_t rr, gg, bb, cc;
static GpioLevel presence;
static unsigned sample_reads;
typedef struct { uint16_t red, green, blue, clear; } Rgbc;
static Rgbc classifier_input;
static Color classifier_reply;

uint32_t millis(void) { return now_ms; }

bool vl6180_event(void) {
    bool e = event_pending;
    event_pending = false;
    return e;
}

uint8_t vl6180_int_pin_level(void) { return int_level; }

bool vl6180_read_status_range(uint8_t *s, uint8_t *r) {
    if (s)
        *s = 0;
    if (r)
        *r = 20;
    return true;
}

void vl6180_clear_interrupt(void) {}

bool vl6180_init(void) { return true; }

bool vl6180_config_threshold_mm(uint8_t t, uint8_t h) {
    (void)t;
    (void)h;
    return true;
}


bool apds9960_init(void) { return true; }

bool apds9960_read_rgbc(uint16_t *r, uint16_t *g, uint16_t *b, uint16_t *c) {
    sample_reads++;
    if (!read_ok)
        return false;
    *r = rr;
    *g = gg;
    *b = bb;
    *c = cc;
    return true;
}

Color apds9960_classify(uint16_t r, uint16_t g, uint16_t b, uint16_t c) {
    classifier_input = (Rgbc){r, g, b, c};
    return classifier_reply;
}

void gpio_write(GpioPin pin, GpioLevel level) {
    if (pin == GPIO_PIN_PRESENCE_LED)
        presence = level;
}

int uart_write(const char *s) {
    (void)s;
    return 0;
}

static int poll_at(uint32_t time, bool event, SenseResult *out) {
    now_ms = time;
    event_pending = event;
    return sense_poll(out);
}

static SenseResult finish_at(uint32_t last_event) {
    SenseResult out = {0};
    TEST_ASSERT_EQUAL_INT(1, poll_at(last_event + VL6180_QUIET_TIMEOUT_MS + 1, false, &out));
    return out;
}

// Keep generating range events while the brick is over the sensor.
static SenseResult pass_brick(uint32_t start, uint32_t dwell) {
    SenseResult out;
    for (uint32_t elapsed = 0; elapsed < dwell; elapsed += VL6180_MEAS_PERIOD_MS) {
        TEST_ASSERT_EQUAL_INT(0, poll_at(start + elapsed, true, &out));
    }
    TEST_ASSERT_EQUAL_INT(0, poll_at(start + dwell, true, &out));
    return finish_at(start + dwell);
}


void setUp(void) {
    now_ms = 0;
    event_pending = false;
    int_level = 1;
    read_ok = true;
    presence = GPIO_LOW;
    sample_reads = 0;
    classifier_input = (Rgbc){0};
    classifier_reply = COLOR_OTHER;
    rr = 100;
    gg = 10;
    bb = 10;
    cc = 100;
    decide_get_belt_mm_per_s_IgnoreAndReturn(50);
    sense_init();
}

void tearDown(void) {}


void test_UT25_idle_keeps_led_off_and_does_not_read_color(void) {
    SenseResult out;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100, false, &out));
    TEST_ASSERT_EQUAL(GPIO_LOW, presence);
    TEST_ASSERT_EQUAL_UINT(0, sample_reads);
}

void test_UT26_event_lights_presence_led_without_completing(void) {
    SenseResult out;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100, true, &out));
    TEST_ASSERT_EQUAL(GPIO_HIGH, presence);
}

void test_UT27_quiet_timeout_is_measured_from_last_event(void) {
    SenseResult out;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100, true, &out));
    TEST_ASSERT_EQUAL_INT(0, poll_at(300, true, &out));
    TEST_ASSERT_EQUAL_INT(0, poll_at(300 + VL6180_QUIET_TIMEOUT_MS, false, &out));
    out = finish_at(300);
    TEST_ASSERT_EQUAL_UINT32(100, out.ev.t_enter_ms);
    TEST_ASSERT_EQUAL_UINT32(300, out.ev.t_exit_ms);
    TEST_ASSERT_EQUAL_UINT32(200, out.length.dwell_ms);
    TEST_ASSERT_FALSE(out.ev.present);
    TEST_ASSERT_EQUAL_INT(0, poll_at(now_ms + 1, false, &out));
    TEST_ASSERT_EQUAL(GPIO_LOW, presence);
}

static void check_length(uint32_t dwell, uint16_t mm, LengthClass size) {
    SenseResult out = pass_brick(100, dwell); // 50 mm/s
    TEST_ASSERT_EQUAL_UINT32(dwell, out.length.dwell_ms);
    TEST_ASSERT_EQUAL_UINT16(mm, out.length.length_mm);
    TEST_ASSERT_EQUAL(size, out.length.cls);
}

void test_UT28_49_mm_is_small(void) { check_length(980, 49, LEN_SMALL); }
void test_UT28_50_mm_is_not_small(void) { check_length(1000, 50, LEN_NOT_SMALL); }
void test_UT28_51_mm_is_not_small(void) { check_length(1020, 51, LEN_NOT_SMALL); }

void test_UT29_held_object_does_not_wrap_to_a_short_length(void) {
    // At 50 mm/s this is 65550 mm, or just 14 mm if truncated to 16 bits.
    SenseResult out = pass_brick(100, 1311000);
    TEST_ASSERT_EQUAL(LEN_NOT_SMALL, out.length.cls);
    TEST_ASSERT_TRUE(out.length.length_mm >= LENGTH_SMALL_MAX_MM);
}

void test_UT30_two_objects_one_second_apart_are_separate_sessions(void) {
    SenseResult first = pass_brick(100, 200);
    SenseResult second = pass_brick(1300, 100);
    TEST_ASSERT_EQUAL_UINT32(100, first.ev.t_enter_ms);
    TEST_ASSERT_EQUAL_UINT32(300, first.ev.t_exit_ms);
    TEST_ASSERT_EQUAL_UINT32(1300, second.ev.t_enter_ms);
    TEST_ASSERT_EQUAL_UINT32(1400, second.ev.t_exit_ms);
}

// Check the average passed to the driver and the color propagated back.
// Driver classification thresholds are not part of this application-layer test.
static void check_color_pass(Rgbc first, Rgbc second, Color expected) {
    SenseResult out;
    classifier_reply = expected;
    rr = first.red; gg = first.green; bb = first.blue; cc = first.clear;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100, true, &out));
    rr = second.red; gg = second.green; bb = second.blue; cc = second.clear;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100 + VL6180_MEAS_PERIOD_MS, true, &out));
    read_ok = false; // Failed read during quiet time must not dilute the average.
    out = finish_at(100 + VL6180_MEAS_PERIOD_MS);
    TEST_ASSERT_EQUAL_UINT16((first.red + second.red) / 2, classifier_input.red);
    TEST_ASSERT_EQUAL_UINT16((first.green + second.green) / 2, classifier_input.green);
    TEST_ASSERT_EQUAL_UINT16((first.blue + second.blue) / 2, classifier_input.blue);
    TEST_ASSERT_EQUAL_UINT16((first.clear + second.clear) / 2, classifier_input.clear);
    TEST_ASSERT_EQUAL(expected, out.color);
    TEST_ASSERT_FALSE(out.ambiguous);
    TEST_ASSERT_EQUAL(LEN_SMALL, out.length.cls);
}

void test_UT31_red_brick(void) {
    check_color_pass((Rgbc){170, 20, 10, 210}, (Rgbc){190, 24, 16, 240}, COLOR_RED);
}
void test_UT31_green_brick(void) {
    check_color_pass((Rgbc){18, 170, 12, 210}, (Rgbc){22, 190, 16, 240}, COLOR_GREEN);
}
void test_UT31_blue_brick(void) {
    check_color_pass((Rgbc){18, 12, 170, 210}, (Rgbc){22, 16, 190, 240}, COLOR_BLUE);
}
void test_UT31_neutral_brick(void) {
    check_color_pass((Rgbc){60, 59, 61, 190}, (Rgbc){70, 71, 69, 220}, COLOR_OTHER);
}

void test_UT32_clear_below_50_is_ambiguous(void) {
    cc = 49;
    SenseResult out = pass_brick(100, 100);
    TEST_ASSERT_TRUE(out.ambiguous);
}

void test_clear_at_50_is_not_ambiguous(void) {
    cc = 50;
    SenseResult out = pass_brick(100, 100);
    TEST_ASSERT_FALSE(out.ambiguous);
}

void test_UT33_null_output_on_completion_leaves_detector_idle(void) {
    SenseResult out;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100, true, &out));
    poll_at(101 + VL6180_QUIET_TIMEOUT_MS, false, NULL);
    TEST_ASSERT_EQUAL_INT(0, poll_at(now_ms + 1, false, &out));
}

void test_UT34_reinit_discards_partial_session(void) {
    SenseResult out;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100, true, &out));
    sense_init();
    TEST_ASSERT_EQUAL_INT(0, poll_at(101 + VL6180_QUIET_TIMEOUT_MS, false, &out));
    out = pass_brick(1000, 200);
    TEST_ASSERT_EQUAL_UINT32(1000, out.ev.t_enter_ms);
    TEST_ASSERT_EQUAL_UINT32(1200, out.ev.t_exit_ms);
}

void test_active_low_pin_recovers_a_missed_event(void) {
    SenseResult out;
    int_level = 0;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100, false, &out));
    TEST_ASSERT_EQUAL(GPIO_HIGH, presence);
    int_level = 1;
    out = finish_at(100);
    TEST_ASSERT_EQUAL_UINT32(100, out.ev.t_enter_ms);
}

void test_no_color_sample_before_next_measurement_period(void) {
    SenseResult out;
    TEST_ASSERT_EQUAL_INT(0, poll_at(100, true, &out));
    TEST_ASSERT_EQUAL_UINT(1, sample_reads);
    TEST_ASSERT_EQUAL_INT(0, poll_at(100 + VL6180_MEAS_PERIOD_MS - 1, false, &out));
    TEST_ASSERT_EQUAL_UINT(1, sample_reads);
    TEST_ASSERT_EQUAL_INT(0, poll_at(100 + VL6180_MEAS_PERIOD_MS, false, &out));
    TEST_ASSERT_EQUAL_UINT(2, sample_reads);
}
