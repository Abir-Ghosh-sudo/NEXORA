#pragma once

#include <cstddef>
#include <string_view>

namespace nexora::configuration {

[[nodiscard]]
inline bool isValidJsonUtf8(std::string_view value) noexcept
{
    const auto isContinuation = [](unsigned char byte) noexcept {
        return (byte & 0xC0U) == 0x80U;
    };

    std::size_t offset = 0;
    while (offset < value.size())
    {
        const auto first = static_cast<unsigned char>(value[offset]);
        if (first <= 0x7FU)
        {
            ++offset;
            continue;
        }

        if (first >= 0xC2U && first <= 0xDFU)
        {
            if (offset + 1U >= value.size() ||
                !isContinuation(static_cast<unsigned char>(value[offset + 1U])))
                return false;
            offset += 2U;
            continue;
        }

        if (first >= 0xE0U && first <= 0xEFU)
        {
            if (offset + 2U >= value.size())
                return false;
            const auto second = static_cast<unsigned char>(value[offset + 1U]);
            const auto third = static_cast<unsigned char>(value[offset + 2U]);
            if (!isContinuation(second) || !isContinuation(third) ||
                (first == 0xE0U && second < 0xA0U) ||
                (first == 0xEDU && second >= 0xA0U))
                return false;
            offset += 3U;
            continue;
        }

        if (first >= 0xF0U && first <= 0xF4U)
        {
            if (offset + 3U >= value.size())
                return false;
            const auto second = static_cast<unsigned char>(value[offset + 1U]);
            const auto third = static_cast<unsigned char>(value[offset + 2U]);
            const auto fourth = static_cast<unsigned char>(value[offset + 3U]);
            if (!isContinuation(second) || !isContinuation(third) ||
                !isContinuation(fourth) ||
                (first == 0xF0U && second < 0x90U) ||
                (first == 0xF4U && second > 0x8FU))
                return false;
            offset += 4U;
            continue;
        }

        return false;
    }

    return true;
}

} // namespace nexora::configuration
