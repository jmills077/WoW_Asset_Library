#pragma once

#include <cstdint>
#include <type_traits>

namespace wow::assets
{
    struct Rgba8
    {
        std::uint8_t r = 0;
        std::uint8_t g = 0;
        std::uint8_t b = 0;
        std::uint8_t a = 255;

        constexpr bool operator==(
            const Rgba8&
            ) const noexcept = default;
    };

    static_assert(sizeof(Rgba8) == 4);

    static_assert(
        std::is_trivially_copyable_v<Rgba8>
        );

    static_assert(
        std::is_standard_layout_v<Rgba8>
        );
}