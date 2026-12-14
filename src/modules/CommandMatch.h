#pragma once

// "<command>" or "<command> <target>" in any case, where the target is this radio's short name or the last four hex
// digits of its node number. Plain code with no firmware dependencies, unit tested natively.

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace CommandMatch
{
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

/// True if `input` is `command`, alone (every radio with the command answers) or followed by `shortName` or `idHex`.
inline bool matches(const uint8_t *input, size_t inputLength, const char *command, const char *shortName, const char *idHex)
{
    const size_t commandLength = command ? std::strlen(command) : 0;
    if (!input || commandLength == 0 || inputLength < commandLength) {
        return false;
    }
    if (!equalsIgnoreCase(input, commandLength, command)) {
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
        return true;
    }
    return equalsIgnoreCase(input + start, end - start, shortName) || equalsIgnoreCase(input + start, end - start, idHex);
}
} // namespace CommandMatch
