#pragma once

// MQTT test: "mqtt" in any case, alone or followed by this radio's short name or last four hex digits of its node
// number, makes the radio send a PKI text DM to MQTT_TEST_DEST (Gate) that any MQTT gateway hearing it uploads, then
// tells the asker. Plain code, unit tested natively (test/test_mqtt_test); ReplyBotModule sends the packets.

#include "CommandMatch.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace MqttTestReply
{
enum class Result : uint8_t { Sent, NoKey, TooSoon };

inline bool matches(const uint8_t *input, size_t inputLength, const char *shortName, const char *idHex)
{
    return CommandMatch::matches(input, inputLength, "mqtt", shortName, idHex);
}

inline size_t clamp(int written, size_t capacity)
{
    if (written < 0 || capacity == 0) {
        return 0;
    }
    return static_cast<size_t>(written) < capacity ? static_cast<size_t>(written) : capacity - 1;
}

/// The DM to Gate, for example "MQTT test 1a2b3c4d from Mel 7BD8, asked by Chad 4545".
inline size_t buildTestText(char *out, size_t capacity, uint32_t packetId, const char *self, const char *asker)
{
    return clamp(
        std::snprintf(out, capacity, "MQTT test %08x from %s, asked by %s", static_cast<unsigned>(packetId), self, asker),
        capacity);
}

/// The answer to the asker, for example "Mel 7BD8: MQTT test 1a2b3c4d sent to Gate by PKI DM".
inline size_t buildReply(char *out, size_t capacity, const char *self, Result result, uint32_t packetId, const char *destName,
                         uint32_t waitSecs)
{
    switch (result) {
    case Result::Sent:
        return clamp(std::snprintf(out, capacity, "%s: MQTT test %08x sent to %s by PKI DM", self,
                                   static_cast<unsigned>(packetId), destName),
                     capacity);
    case Result::NoKey:
        return clamp(std::snprintf(out, capacity, "%s: MQTT test not sent, no public key for %s yet", self, destName), capacity);
    case Result::TooSoon:
    default:
        return clamp(
            std::snprintf(out, capacity, "%s: MQTT test not sent, try again in %u s", self, static_cast<unsigned>(waitSecs)),
            capacity);
    }
}
} // namespace MqttTestReply
