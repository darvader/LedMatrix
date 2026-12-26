#include <unity.h>
#include "mode/ThemeShowMode.h"

static int active = 0;  // themes that hold resources right now

class FakeTheme : public IDisplayMode {
public:
    explicit FakeTheme(uint16_t delay) : delay_(delay) {}
    void init() override { ++inits; ++active; TEST_ASSERT_EQUAL(1, active); }
    void update() override { ++updates; }
    void cleanup() override { ++cleanups; --active; }
    uint16_t frameDelayMs() const override { return delay_; }
    int inits = 0, updates = 0, cleanups = 0;

private:
    uint16_t delay_;
};

void setUp() { active = 0; mockMillis() = 1000; }
void tearDown() {}

void test_plays_in_order_and_loops() {
    FakeTheme a(10), b(20), c(30);
    ThemeShowMode show;
    show.addTheme(&a, 100);
    show.addTheme(&b, 200);
    show.addTheme(&c, 50);
    show.init();
    show.update();
    TEST_ASSERT_EQUAL(10, show.frameDelayMs());
    mockMillis() += 99;
    show.update();
    TEST_ASSERT_EQUAL(10, show.frameDelayMs());
    mockMillis() += 1;
    show.update();
    TEST_ASSERT_EQUAL(20, show.frameDelayMs());
    TEST_ASSERT_EQUAL(1, a.cleanups);
    TEST_ASSERT_EQUAL(1, b.updates);
    mockMillis() += 200;
    show.update();
    TEST_ASSERT_EQUAL(30, show.frameDelayMs());
    mockMillis() += 50;
    show.update();
    TEST_ASSERT_EQUAL(10, show.frameDelayMs());
    TEST_ASSERT_EQUAL(2, a.inits);
}

void test_cleanup_releases_theme_and_restarts_with_first() {
    FakeTheme a(10), b(20);
    ThemeShowMode show;
    show.addTheme(&a, 100);
    show.addTheme(&b, 100);
    show.init();
    mockMillis() += 100;
    show.update();
    show.cleanup();
    TEST_ASSERT_EQUAL(0, active);
    show.cleanup();
    TEST_ASSERT_EQUAL(0, active);
    show.init();
    TEST_ASSERT_EQUAL(10, show.frameDelayMs());
}

void test_survives_millis_overflow() {
    FakeTheme a(10), b(20);
    ThemeShowMode show;
    show.addTheme(&a, 100);
    show.addTheme(&b, 100);
    mockMillis() = 0xFFFFFFFFul - 49;
    show.init();
    mockMillis() = 49;  // 99 ms later
    show.update();
    TEST_ASSERT_EQUAL(10, show.frameDelayMs());
    mockMillis() = 50;
    show.update();
    TEST_ASSERT_EQUAL(20, show.frameDelayMs());
}

void test_empty_show_does_nothing() {
    ThemeShowMode show;
    show.addTheme(nullptr, 100);
    show.init();
    show.update();
    show.cleanup();
    TEST_ASSERT_EQUAL(20, show.frameDelayMs());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_plays_in_order_and_loops);
    RUN_TEST(test_cleanup_releases_theme_and_restarts_with_first);
    RUN_TEST(test_survives_millis_overflow);
    RUN_TEST(test_empty_show_does_nothing);
    return UNITY_END();
}
