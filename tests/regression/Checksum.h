#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace wow::regression
{
    class Checksum
    {
    public:
        Checksum() noexcept = default;

        void appendBytes(
            std::span<const std::byte> bytes) noexcept;

        void appendUInt8(std::uint8_t value) noexcept;
        void appendUInt16(std::uint16_t value) noexcept;
        void appendUInt32(std::uint32_t value) noexcept;
        void appendUInt64(std::uint64_t value) noexcept;

        void appendFloat(float value) noexcept;

        [[nodiscard]] std::uint64_t value() const noexcept;
        [[nodiscard]] std::string hex() const;

        void reset() noexcept;

    private:
        static constexpr std::uint64_t kOffsetBasis =
            14695981039346656037ULL;

        static constexpr std::uint64_t kPrime =
            1099511628211ULL;

        std::uint64_t m_value = kOffsetBasis;
    };
}