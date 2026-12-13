#pragma once

// Location echo: "loc", "Loc", "gps", "Gps" or "GPS", alone or followed by this radio's short name or last four hex digits of its
// node number, gets back one text with where the radio is and how good its position is. Plain code with no
// firmware dependencies, so it is unit tested natively (test/test_location_reply). ReplyBotModule fills a Fix
// from localPosition, gpsStatus and powerStatus, and answers only on a private channel or by PKI DM.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace LocationReply
{
enum class Source : uint8_t { Unset, Manual, Internal, External };

struct Fix {
    bool hasPosition = false;
    int32_t latitudeI = 0; // 1e-7 degrees
    int32_t longitudeI = 0;
    bool hasAltitude = false;
    int32_t altitude = 0; // meters
    bool hasGps = false;  // GPS hardware present and talking
    bool hasLock = false; // GPS lock right now
    uint32_t fixType = 0; // 2 or 3 from GSA, 0 unknown
    uint32_t satsInView = 0;
    uint32_t hdop = 0; // hundredths, 0 unknown
    bool ageKnown = false;
    uint32_t ageSecs = 0;
    bool hasSpeed = false;
    uint32_t speedKmh = 0;
    bool hasTrack = false;
    uint32_t track = 0; // 1e-5 degrees
    Source source = Source::Unset;
    bool fixedPosition = false; // config.position.fixed_position
    int battery = -1;           // percent, -1 none
    bool usb = false;
};

inline bool isWhitespace(uint8_t value)
{
    return value == ' ' || value == '\t' || value == '\r' || value == '\n' || value == '\f' || value == '\v';
}

inline uint8_t lower(uint8_t c)
{
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

inline bool equalsIgnoreCase(const uint8_t *a, size_t aLength, const char *b)
{
    if (!b || std::strlen(b) != aLength) {
        return false;
    }
    for (size_t i = 0; i < aLength; ++i) {
        if (lower(a[i]) != lower(static_cast<uint8_t>(b[i]))) {
            return false;
        }
    }
    return true;
}

/// True if this radio should answer. `shortName` and `idHex` (last four hex digits of the node number) are the names
/// a targeted request may use, compared without case.
inline bool matches(const uint8_t *input, size_t inputLength, const char *shortName, const char *idHex)
{
    constexpr size_t commandLength = 3;
    if (!input || inputLength < commandLength) {
        return false;
    }
    static const char *const commands[] = {"loc", "Loc", "gps", "Gps", "GPS"}; // not "LOC", as echo ignores "ECHO"
    bool command = false;
    for (const char *c : commands) {
        command = command || std::memcmp(input, c, commandLength) == 0;
    }
    if (!command) {
        return false;
    }
    if (inputLength > commandLength && !isWhitespace(input[commandLength])) {
        return false;
    }

    size_t start = commandLength;
    while (start < inputLength && isWhitespace(input[start])) {
        ++start;
    }
    size_t end = inputLength;
    while (end > start && isWhitespace(input[end - 1])) {
        --end;
    }
    if (start == end) {
        return true; // plain "loc": every radio with location echo answers
    }
    return equalsIgnoreCase(input + start, end - start, shortName) || equalsIgnoreCase(input + start, end - start, idHex);
}

/// "38.81234" from 1e-7 degrees, rounded to 5 decimals.
inline void formatDegrees(int32_t valueI, char *out, size_t capacity)
{
    const bool negative = valueI < 0;
    const uint64_t magnitude = negative ? static_cast<uint64_t>(-static_cast<int64_t>(valueI)) : static_cast<uint64_t>(valueI);
    const uint64_t rounded = (magnitude + 50) / 100; // 1e-5 degrees
    std::snprintf(out, capacity, "%s%u.%05u", negative ? "-" : "", static_cast<unsigned>(rounded / 100000),
                  static_cast<unsigned>(rounded % 100000));
}

inline void formatAge(uint32_t secs, char *out, size_t capacity)
{
    if (secs < 60) {
        std::snprintf(out, capacity, "%u s ago", static_cast<unsigned>(secs));
    } else if (secs < 3600) {
        std::snprintf(out, capacity, "%u min ago", static_cast<unsigned>(secs / 60));
    } else if (secs < 48 * 3600) {
        std::snprintf(out, capacity, "%u h ago", static_cast<unsigned>(secs / 3600));
    } else {
        std::snprintf(out, capacity, "%u d ago", static_cast<unsigned>(secs / 86400));
    }
}

inline const char *compassPoint(uint32_t track)
{
    static const char *const points[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    const uint32_t degrees = (track / 100000) % 360;
    return points[((degrees * 10 + 225) / 450) % 8];
}

/// Appends with snprintf semantics; `used` never passes capacity - 1.
inline void append(char *out, size_t capacity, size_t &used, const char *format, const char *a = "", const char *b = "")
{
    if (used + 1 >= capacity) {
        return;
    }
    const int n = std::snprintf(out + used, capacity - used, format, a, b);
    if (n > 0) {
        used += static_cast<size_t>(n) < capacity - used ? static_cast<size_t>(n) : capacity - used - 1;
    }
}

inline void appendPower(const Fix &fix, char *out, size_t capacity, size_t &used)
{
    char text[16];
    if (fix.battery >= 0 && fix.battery <= 100) {
        std::snprintf(text, sizeof(text), "batt %d%%", fix.battery);
        append(out, capacity, used, " | %s", text);
    } else if (fix.usb) {
        append(out, capacity, used, " | USB");
    }
}

/// Builds the reply text (not NUL-terminated in the count). Returns its length.
inline size_t build(const char *name, const Fix &fix, char *out, size_t capacity)
{
    if (!out || capacity == 0) {
        return 0;
    }
    out[0] = '\0';
    size_t used = 0;
    char lat[16], lon[16], age[16], text[48];
    formatDegrees(fix.latitudeI, lat, sizeof(lat));
    formatDegrees(fix.longitudeI, lon, sizeof(lon));
    if (fix.ageKnown) {
        formatAge(fix.ageSecs, age, sizeof(age));
    }

    const bool fixed = fix.fixedPosition || fix.source == Source::Manual;
    const bool gpsSource = fix.source == Source::Internal || (fix.source == Source::Unset && fix.hasGps);
    if (!fixed && gpsSource && !fix.hasLock) {
        // GPS radio without a lock: say so, then the last fix if there is one
        std::snprintf(text, sizeof(text), "no GPS fix (%u sats in view)", static_cast<unsigned>(fix.satsInView));
        append(out, capacity, used, "%s: %s", name, text);
        if (fix.hasPosition) {
            append(out, capacity, used, ". Last fix");
            if (fix.ageKnown) {
                append(out, capacity, used, " %s", age);
            }
            append(out, capacity, used, " at %s,%s", lat, lon);
        } else {
            append(out, capacity, used, ", never had a fix");
        }
        appendPower(fix, out, capacity, used);
        return used;
    }
    if (!fix.hasPosition) {
        append(out, capacity, used, "%s: no position", name);
        appendPower(fix, out, capacity, used);
        return used;
    }

    append(out, capacity, used, "%s @ %s", name, lat);
    append(out, capacity, used, ",%s", lon);
    if (fix.hasAltitude) {
        std::snprintf(text, sizeof(text), "%d m", static_cast<int>(fix.altitude));
        append(out, capacity, used, " alt %s", text);
    }

    if (fixed) {
        append(out, capacity, used, " | fixed position");
    } else if (gpsSource) {
        const char *kind = fix.fixType == 3 ? "3D fix" : fix.fixType == 2 ? "2D fix" : "GPS fix";
        std::snprintf(text, sizeof(text), "%u sats", static_cast<unsigned>(fix.satsInView));
        append(out, capacity, used, " | %s, %s", kind, text);
        if (fix.hdop) {
            std::snprintf(text, sizeof(text), "%u.%u", static_cast<unsigned>(fix.hdop / 100),
                          static_cast<unsigned>((fix.hdop % 100) / 10));
            append(out, capacity, used, ", HDOP %s", text);
        }
    } else if (fix.source == Source::External) {
        append(out, capacity, used, " | from phone");
    } else {
        append(out, capacity, used, " | last known");
    }

    if (!fixed && fix.ageKnown) {
        append(out, capacity, used, " | %s", age);
    }
    if (gpsSource && !fixed && fix.hasSpeed) {
        const uint32_t mph = (fix.speedKmh * 621 + 500) / 1000;
        if (mph < 2) {
            append(out, capacity, used, " | stopped");
        } else {
            std::snprintf(text, sizeof(text), "%u mph", static_cast<unsigned>(mph));
            append(out, capacity, used, " | %s", text);
            if (fix.hasTrack) {
                append(out, capacity, used, " %s", compassPoint(fix.track));
            }
        }
    }
    appendPower(fix, out, capacity, used);
    return used;
}
} // namespace LocationReply
