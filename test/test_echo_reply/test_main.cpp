#include "TestUtil.h"
#include "modules/EchoReply.h"
#include <Arduino.h>

#include <cstring>
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

static void assertReply(const char *input, const char *expected)
{
    uint8_t output[256] = {0};
    size_t outputLength = 0;
    TEST_ASSERT_TRUE(
        EchoReply::build(reinterpret_cast<const uint8_t *>(input), std::strlen(input), output, sizeof(output), outputLength));
    TEST_ASSERT_EQUAL_size_t(std::strlen(expected), outputLength);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, output, outputLength);
}

static void assertIgnored(const char *input)
{
    uint8_t output[256] = {0};
    size_t outputLength = 99;
    TEST_ASSERT_FALSE(
        EchoReply::build(reinterpret_cast<const uint8_t *>(input), std::strlen(input), output, sizeof(output), outputLength));
    TEST_ASSERT_EQUAL_size_t(0, outputLength);
}

void test_echoes_text()
{
    assertReply("echo hello mesh", "received = hello mesh");
    assertReply("Echo hello mesh", "received = hello mesh");
}

void test_echo_without_text()
{
    assertReply("echo", "received = ");
    assertReply("Echo", "received = ");
}

void test_removes_separator_whitespace()
{
    assertReply("echo  \t\r\nhello", "received = hello");
}

void test_requires_supported_standalone_first_word()
{
    assertReply("ECHO hello", "received = hello");
    assertReply("eChO hello", "received = hello");
    assertIgnored("echoes hello");
    assertIgnored("Echoes hello");
    assertIgnored("please echo hello");
    assertIgnored(" echo hello");
}

void test_truncates_to_payload_capacity()
{
    constexpr char input[] = "echo 123456789012345";
    constexpr char expected[] = "received = 123456789";
    uint8_t output[sizeof(expected) - 1] = {0};
    size_t outputLength = 0;

    TEST_ASSERT_TRUE(
        EchoReply::build(reinterpret_cast<const uint8_t *>(input), sizeof(input) - 1, output, sizeof(output), outputLength));
    TEST_ASSERT_EQUAL_size_t(sizeof(output), outputLength);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, output, outputLength);
}

void setup()
{
    initializeTestEnvironment();
    UNITY_BEGIN();
    RUN_TEST(test_echoes_text);
    RUN_TEST(test_echo_without_text);
    RUN_TEST(test_removes_separator_whitespace);
    RUN_TEST(test_requires_supported_standalone_first_word);
    RUN_TEST(test_truncates_to_payload_capacity);
    exit(UNITY_END());
}

void loop() {}
