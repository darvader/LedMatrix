#include <unity.h>
#include "mode/NewYearCountdown.h"

static constexpr uint32_t NONE = NewYearCountdown::NONE;

static uint32_t at(int h, int m, int s) { return h * 3600ul + m * 60ul + s; }

void setUp() {}
void tearDown() {}

void test_counts_down_on_31_december() {
    NewYearCountdown n = NewYearCountdown::at(2026, 12, 31, at(23, 59, 59));
    TEST_ASSERT_EQUAL(2027, n.year);
    TEST_ASSERT_EQUAL(1, n.before);
    TEST_ASSERT_EQUAL(NONE, n.after);
    TEST_ASSERT_TRUE(n.real);
    n = NewYearCountdown::at(2026, 12, 31, 0);
    TEST_ASSERT_EQUAL(86400, n.before);
    // No rehearsals on the day itself.
    n = NewYearCountdown::at(2026, 12, 31, at(20, 0, 5));
    TEST_ASSERT_EQUAL(NONE, n.after);
}

void test_celebrates_after_midnight() {
    NewYearCountdown n = NewYearCountdown::at(2027, 1, 1, 0);
    TEST_ASSERT_EQUAL(2027, n.year);
    TEST_ASSERT_EQUAL(0, n.after);
    TEST_ASSERT_EQUAL(NONE, n.before);
    TEST_ASSERT_EQUAL(599, NewYearCountdown::at(2027, 1, 1, 599).after);
    TEST_ASSERT_EQUAL(0, NewYearCountdown::at(2027, 1, 1, 600).after);
    TEST_ASSERT_EQUAL(NONE, NewYearCountdown::at(2027, 1, 1, 640).after);
    TEST_ASSERT_EQUAL(NONE, NewYearCountdown::at(2027, 1, 1, 895).before);
}

void test_rehearses_every_five_minutes() {
    NewYearCountdown n = NewYearCountdown::at(2026, 12, 26, at(20, 4, 50));
    TEST_ASSERT_EQUAL(2027, n.year);
    TEST_ASSERT_EQUAL(10, n.before);
    TEST_ASSERT_FALSE(n.real);
    TEST_ASSERT_EQUAL(NONE, NewYearCountdown::at(2026, 12, 26, at(20, 4, 49)).before);
    TEST_ASSERT_EQUAL(0, NewYearCountdown::at(2026, 12, 26, at(20, 5, 0)).after);
    TEST_ASSERT_EQUAL(39, NewYearCountdown::at(2026, 12, 26, at(20, 5, 39)).after);
    TEST_ASSERT_EQUAL(NONE, NewYearCountdown::at(2026, 12, 26, at(20, 5, 40)).after);
    TEST_ASSERT_EQUAL(2027, NewYearCountdown::at(2027, 1, 6, at(20, 5, 0)).year);
}

void test_no_rehearsal_at_midnight() {
    TEST_ASSERT_EQUAL(NONE, NewYearCountdown::at(2026, 12, 30, at(23, 59, 55)).before);
    TEST_ASSERT_EQUAL(NONE, NewYearCountdown::at(2027, 1, 2, 3).after);
}

void test_waits_for_the_date() {
    NewYearCountdown n = NewYearCountdown::at(1970, 1, 1, at(1, 0, 5));
    TEST_ASSERT_EQUAL(0, n.year);
    TEST_ASSERT_EQUAL(NONE, n.before);
    TEST_ASSERT_EQUAL(NONE, n.after);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_counts_down_on_31_december);
    RUN_TEST(test_celebrates_after_midnight);
    RUN_TEST(test_rehearses_every_five_minutes);
    RUN_TEST(test_no_rehearsal_at_midnight);
    RUN_TEST(test_waits_for_the_date);
    return UNITY_END();
}
