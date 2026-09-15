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

    const bool hasLowercaseTrigger = std::memcmp(input, command, commandLength) == 0;
    const bool hasCapitalizedTrigger = input[0] == 'E' && std::memcmp(input + 1, command + 1, commandLength - 1) == 0;
    if (!hasLowercaseTrigger && !hasCapitalizedTrigger) {
        return false;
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
