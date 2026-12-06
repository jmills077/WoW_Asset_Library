#pragma once

#include <cstddef>
#include <cstdint>

namespace wow::formats::m2
{
    inline constexpr std::size_t
        M2MaterialRecordSize = 4;

    struct M2Material
    {
        std::uint16_t flags = 0;

        std::uint16_t blendingMode = 0;

        constexpr bool operator==(
            const M2Material&) const noexcept = default;
    };
}