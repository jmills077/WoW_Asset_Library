#include "Checksum.h"

#include <bit>
#include <limits>

namespace wow::regression
{
    static_assert(sizeof(float) == sizeof(std::uint32_t),
        "Checksum requires 32-bit floating-point values.");

    static_assert(std::numeric_limits<float>::is_iec559,
        "Checksum requires IEEE-754 floating-point representation.");

    void Checksum::appendBytes(
        std::span<const std::byte> bytes) noexcept
    {
        for (const auto byte : bytes)
        {
            appendUInt8(std::to_integer<std::uint8_t>(byte));
        }
    }

    void Checksum::appendUInt8(std::uint8_t value) noexcept
    {
        m_value ^= value;
        m_value *= kPrime;
    }

    void Checksum::appendUInt16(std::uint16_t value) noexcept
    {
        for (unsigned int shift = 0; shift < 16; shift += 8)
        {
            appendUInt8(
                static_cast<std::uint8_t>(value >> shift));
        }
    }

    void Checksum::appendUInt32(std::uint32_t value) noexcept
    {
        for (unsigned int shift = 0; shift < 32; shift += 8)
        {
            appendUInt8(
                static_cast<std::uint8_t>(value >> shift));
        }
    }

    void Checksum::appendUInt64(std::uint64_t value) noexcept
    {
        for (unsigned int shift = 0; shift < 64; shift += 8)
        {
            appendUInt8(
                static_cast<std::uint8_t>(value >> shift));
        }
    }

    void Checksum::appendFloat(float value) noexcept
    {
        appendUInt32(std::bit_cast<std::uint32_t>(value));
    }

    std::uint64_t Checksum::value() const noexcept
    {
        return m_value;
    }

    std::string Checksum::hex() const
    {
        constexpr char digits[] = "0123456789abcdef";

        std::string result(16, '0');

        auto remaining = m_value;

        for (std::size_t i = result.size(); i > 0; --i)
        {
            result[i - 1] = digits[remaining & 0x0FULL];
            remaining >>= 4;
        }

        return result;
    }

    void Checksum::reset() noexcept
    {
        m_value = kOffsetBasis;
    }
}