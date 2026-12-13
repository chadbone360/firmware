#include "TestUtil.h"
#include "modules/PositionDmPolicy.h"
#include <Arduino.h>

#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

using PositionDmPolicy::shouldSend;

void test_needs_fix()
{
    TEST_ASSERT_FALSE(shouldSend(false, false, false, false, 1000, 200));
    TEST_ASSERT_FALSE(shouldSend(false, true, false, false, 1000, 200));
}

void test_first_fix_sends_at_once()
{
    TEST_ASSERT_TRUE(shouldSend(true, false, true, true, 0, 200));
}

void test_min_gap_blocks_even_after_moving()
{
    TEST_ASSERT_FALSE(shouldSend(true, true, true, true, 5000, 200));
}

void test_moved_far_enough_sends()
{
    TEST_ASSERT_TRUE(shouldSend(true, true, false, true, 200, 200));
    TEST_ASSERT_FALSE(shouldSend(true, true, false, true, 199, 200));
}

void test_heartbeat_sends_when_parked()
{
    TEST_ASSERT_TRUE(shouldSend(true, true, false, false, 0, 200));
}

void setup()
{
    initializeTestEnvironment();
    UNITY_BEGIN();
    RUN_TEST(test_needs_fix);
    RUN_TEST(test_first_fix_sends_at_once);
    RUN_TEST(test_min_gap_blocks_even_after_moving);
    RUN_TEST(test_moved_far_enough_sends);
    RUN_TEST(test_heartbeat_sends_when_parked);
    exit(UNITY_END());
}

void loop() {}
