#include "TestUtil.h"
#include "modules/MqttTestReply.h"
#include <Arduino.h>

#include <cstring>
#include <unity.h>

using MqttTestReply::Result;

void setUp(void) {}
void tearDown(void) {}

static bool m(const char *text)
{
    return MqttTestReply::matches(reinterpret_cast<const uint8_t *>(text), std::strlen(text), "Mel", "7bd8");
}

void test_trigger()
{
    TEST_ASSERT_TRUE(m("mqtt"));
    TEST_ASSERT_TRUE(m("MQTT"));
    TEST_ASSERT_TRUE(m("Mqtt "));
    TEST_ASSERT_TRUE(m("mqtt mel"));
    TEST_ASSERT_TRUE(m("mqtt MEL"));
    TEST_ASSERT_TRUE(m("mqtt 7BD8"));
    TEST_ASSERT_FALSE(m("mqtt com1"));
    TEST_ASSERT_FALSE(m("mqtts"));
    TEST_ASSERT_FALSE(m("mqt"));
    TEST_ASSERT_FALSE(m("test mqtt"));
    TEST_ASSERT_FALSE(m("mqtt mel please"));
    TEST_ASSERT_FALSE(m(""));
}

void test_test_text()
{
    char out[120];
    const size_t length = MqttTestReply::buildTestText(out, sizeof(out), 0x1a2b3c4d, "Mel 7BD8", "Chad 4545");
    TEST_ASSERT_EQUAL_STRING("MQTT test 1a2b3c4d from Mel 7BD8, asked by Chad 4545", out);
    TEST_ASSERT_EQUAL_size_t(std::strlen(out), length);
}

void test_replies()
{
    char out[120];
    MqttTestReply::buildReply(out, sizeof(out), "Mel 7BD8", Result::Sent, 0x0000beef, "Gate", 0);
    TEST_ASSERT_EQUAL_STRING("Mel 7BD8: MQTT test 0000beef sent to Gate by PKI DM", out);
    MqttTestReply::buildReply(out, sizeof(out), "Mel 7BD8", Result::NoKey, 0, "Gate", 0);
    TEST_ASSERT_EQUAL_STRING("Mel 7BD8: MQTT test not sent, no public key for Gate yet", out);
    MqttTestReply::buildReply(out, sizeof(out), "Mel 7BD8", Result::TooSoon, 0, "Gate", 17);
    TEST_ASSERT_EQUAL_STRING("Mel 7BD8: MQTT test not sent, try again in 17 s", out);
}

void test_truncates_to_capacity()
{
    char out[12];
    const size_t length = MqttTestReply::buildTestText(out, sizeof(out), 1, "Mel 7BD8", "Chad 4545");
    TEST_ASSERT_EQUAL_size_t(11, length);
    TEST_ASSERT_EQUAL_STRING("MQTT test 0", out);
}

void setup()
{
    initializeTestEnvironment();
    UNITY_BEGIN();
    RUN_TEST(test_trigger);
    RUN_TEST(test_test_text);
    RUN_TEST(test_replies);
    RUN_TEST(test_truncates_to_capacity);
    exit(UNITY_END());
}

void loop() {}
