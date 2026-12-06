#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <string>

namespace wow::io
{
    class FourCC
    {
    public:
        constexpr FourCC() noexcept = default;

        explicit constexpr FourCC(
            std::uint32_t value) noexcept
            : m_value(value)
        {
        }

        constexpr FourCC(
            char a,
            char b,
            char c,
            char d) noexcept
            : m_value(
                toByte(a) |
                (toByte(b) << 8) |
                (toByte(c) << 16) |
                (toByte(d) << 24))
        {
        }

        explicit constexpr FourCC(
            const char(&characters)[5]) noexcept
            : FourCC(
                characters[0],
                characters[1],
                characters[2],
                characters[3])
        {
        }

        [[nodiscard]]
        constexpr std::uint32_t value() const noexcept
        {
            return m_value;
        }

        [[nodiscard]]
        constexpr std::array<char, 4>
            characters() const noexcept
        {
            return {
                static_cast<char>(m_value & 0xFFu),
                static_cast<char>((m_value >> 8) & 0xFFu),
                static_cast<char>((m_value >> 16) & 0xFFu),
                static_cast<char>((m_value >> 24) & 0xFFu)
            };
        }

        [[nodiscard]]
        std::string toString() const
        {
            const auto chars = characters();

            return std::string(
                chars.data(),
                chars.size());
        }

        constexpr auto operator<=>(
            const FourCC&) const noexcept = default;

    private:
        [[nodiscard]]
        static constexpr std::uint32_t
            toByte(char character) noexcept
        {
            return static_cast<std::uint32_t>(
                static_cast<unsigned char>(character));
        }

        std::uint32_t m_value = 0;
    };
}