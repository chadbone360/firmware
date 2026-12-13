#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace EchoReply
{
constexpr char PREFIX[] = "received = ";

inline bool isWhitespace(uint8_t value)
{
    return value == ' ' || value == '\t' || value == '\r' || value == '\n' || value == '\f' || value == '\v';
}

inline bool build(const uint8_t *input, size_t inputLength, uint8_t *output, size_t outputCapacity, size_t &outputLength)
{
    constexpr char command[] = "echo";
    constexpr size_t commandLength = sizeof(command) - 1;
    constexpr size_t prefixLength = sizeof(PREFIX) - 1;

    outputLength = 0;
    if (!input || !output || inputLength < commandLength || outputCapacity < prefixLength) {
        return false;
    }

    // Any case: echo, Echo, ECHO, eChO.
    for (size_t i = 0; i < commandLength; ++i) {
        const uint8_t c = input[i] >= 'A' && input[i] <= 'Z' ? input[i] + ('a' - 'A') : input[i];
        if (c != static_cast<uint8_t>(command[i])) {
            return false;
        }
    }

    if (inputLength > commandLength && !isWhitespace(input[commandLength])) {
        return false;
    }

    size_t textOffset = commandLength;
    while (textOffset < inputLength && isWhitespace(input[textOffset])) {
        ++textOffset;
    }

    std::memcpy(output, PREFIX, prefixLength);
    const size_t textLength = inputLength - textOffset;
    const size_t available = outputCapacity - prefixLength;
    const size_t copiedTextLength = textLength < available ? textLength : available;
    std::memcpy(output + prefixLength, input + textOffset, copiedTextLength);
    outputLength = prefixLength + copiedTextLength;
    return true;
}
} // namespace EchoReply
