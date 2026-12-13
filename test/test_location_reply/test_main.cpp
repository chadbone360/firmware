#include "TestUtil.h"
#include "modules/LocationReply.h"
#include <Arduino.h>

#include <cstring>
#include <unity.h>

using LocationReply::Fix;
using LocationReply::Source;

void setUp(void) {}
void tearDown(void) {}

static bool m(const char *text)
{
    return LocationReply::matches(reinterpret_cast<const uint8_t *>(text), std::strlen(text), "Com1", "D068");
}

static void assertBuilt(const Fix &fix, const char *expected)
{
    char out[200];
    const size_t length = LocationReply::build("Com1 D068", fix, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING(expected, out);
    TEST_ASSERT_EQUAL_size_t(std::strlen(expected), length);
}

static Fix gpsFix()
{
    Fix f;
    f.hasPosition = true;
    f.latitudeI = 388123449;
    f.longitudeI = -912391450;
    f.hasAltitude = true;
    f.altitude = 182;
    f.hasGps = true;
    f.hasLock = true;
    f.fixType = 3;
    f.satsInView = 9;
    f.hdop = 120;
    f.ageKnown = true;
    f.ageSecs = 150;
    f.hasSpeed = true;
    f.speedKmh = 55;
    f.hasTrack = true;
    f.track = 4500000;
    f.source = Source::Internal;
    f.battery = 87;
    return f;
}

void test_trigger()
{
    TEST_ASSERT_TRUE(m("loc"));
    TEST_ASSERT_TRUE(m("Loc"));
    TEST_ASSERT_TRUE(m("loc  \r\n"));
    TEST_ASSERT_TRUE(m("loc com1"));
    TEST_ASSERT_TRUE(m("Loc COM1 "));
    TEST_ASSERT_TRUE(m("loc d068"));
    TEST_ASSERT_FALSE(m("loc mel"));
    TEST_ASSERT_FALSE(m("loc com1 please"));
    TEST_ASSERT_TRUE(m("LOC"));
    TEST_ASSERT_TRUE(m("lOc COM1"));
    TEST_ASSERT_TRUE(m("gPs"));
    TEST_ASSERT_TRUE(m("gps"));
    TEST_ASSERT_TRUE(m("Gps com1"));
    TEST_ASSERT_TRUE(m("GPS d068"));
    TEST_ASSERT_FALSE(m("gpsd"));
    TEST_ASSERT_FALSE(m("gps mel"));
    TEST_ASSERT_FALSE(m("location"));
    TEST_ASSERT_FALSE(m("Chad: loc"));
    TEST_ASSERT_FALSE(m(" loc"));
    TEST_ASSERT_FALSE(m("lo"));
    TEST_ASSERT_FALSE(m("echo loc"));
}

void test_gps_fix_moving()
{
    assertBuilt(gpsFix(),
                "Com1 D068 @ 38.81234,-91.23915 alt 182 m | 3D fix, 9 sats, HDOP 1.2 | 2 min ago | 34 mph NE | batt 87%");
}

void test_gps_fix_stopped_on_usb()
{
    Fix f = gpsFix();
    f.speedKmh = 1;
    f.battery = -1;
    f.usb = true;
    f.hasAltitude = false;
    f.hdop = 0;
    f.fixType = 0;
    f.ageSecs = 5;
    assertBuilt(f, "Com1 D068 @ 38.81234,-91.23915 | GPS fix, 9 sats | 5 s ago | stopped | USB");
}

void test_no_lock_with_last_fix()
{
    Fix f = gpsFix();
    f.hasLock = false;
    f.satsInView = 3;
    f.ageSecs = 2 * 3600 + 5;
    assertBuilt(f, "Com1 D068: no GPS fix (3 sats in view). Last fix 2 h ago at 38.81234,-91.23915 | batt 87%");
}

void test_no_lock_never_had_fix()
{
    Fix f;
    f.hasGps = true;
    f.satsInView = 0;
    f.battery = 50;
    assertBuilt(f, "Com1 D068: no GPS fix (0 sats in view), never had a fix | batt 50%");
}

void test_phone_position()
{
    Fix f;
    f.hasPosition = true;
    f.latitudeI = 388123220;
    f.longitudeI = -912391470;
    f.source = Source::External;
    f.ageKnown = true;
    f.ageSecs = 3 * 86400;
    f.hasSpeed = true; // ignored: not our GPS
    f.speedKmh = 80;
    f.battery = 101; // "no battery" sentinel: show USB if powered
    f.usb = true;
    assertBuilt(f, "Com1 D068 @ 38.81232,-91.23915 | from phone | 3 d ago | USB");
}

void test_fixed_position()
{
    Fix f;
    f.hasPosition = true;
    f.latitudeI = 388123220;
    f.longitudeI = -912391470;
    f.hasAltitude = true;
    f.altitude = 280;
    f.fixedPosition = true;
    f.source = Source::Manual;
    f.ageKnown = true;
    f.ageSecs = 99999;
    assertBuilt(f, "Com1 D068 @ 38.81232,-91.23915 alt 280 m | fixed position");
}

void test_no_position_no_gps()
{
    Fix f;
    assertBuilt(f, "Com1 D068: no position");
}

void test_southern_and_eastern()
{
    Fix f;
    f.hasPosition = true;
    f.latitudeI = -5; // rounds to 0
    f.longitudeI = 1799999999;
    f.source = Source::Unset;
    assertBuilt(f, "Com1 D068 @ -0.00000,180.00000 | last known");
}

void test_compass_points()
{
    TEST_ASSERT_EQUAL_STRING("N", LocationReply::compassPoint(0));
    TEST_ASSERT_EQUAL_STRING("N", LocationReply::compassPoint(35900000));
    TEST_ASSERT_EQUAL_STRING("E", LocationReply::compassPoint(9000000));
    TEST_ASSERT_EQUAL_STRING("SW", LocationReply::compassPoint(22500000));
    TEST_ASSERT_EQUAL_STRING("NW", LocationReply::compassPoint(31500000));
}

void test_truncates_to_capacity()
{
    char out[20];
    const size_t length = LocationReply::build("Com1 D068", gpsFix(), out, sizeof(out));
    TEST_ASSERT_EQUAL_size_t(19, length);
    TEST_ASSERT_EQUAL_STRING("Com1 D068 @ 38.8123", out);
}

void setup()
{
    initializeTestEnvironment();
    UNITY_BEGIN();
    RUN_TEST(test_trigger);
    RUN_TEST(test_gps_fix_moving);
    RUN_TEST(test_gps_fix_stopped_on_usb);
    RUN_TEST(test_no_lock_with_last_fix);
    RUN_TEST(test_no_lock_never_had_fix);
    RUN_TEST(test_phone_position);
    RUN_TEST(test_fixed_position);
    RUN_TEST(test_no_position_no_gps);
    RUN_TEST(test_southern_and_eastern);
    RUN_TEST(test_compass_points);
    RUN_TEST(test_truncates_to_capacity);
    exit(UNITY_END());
}

void loop() {}
