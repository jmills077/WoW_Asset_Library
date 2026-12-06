#pragma once

#include <cstddef>
#include <cstdint>

namespace wow::assets
{
    struct MeshSection
    {
        std::uint32_t firstIndex = 0;
        std::uint32_t indexCount = 0;

        [[nodiscard]]
        constexpr std::uint32_t triangleCount() const noexcept
        {
            return indexCount / 3;
        }

        [[nodiscard]]
        constexpr bool empty() const noexcept
        {
            return indexCount == 0;
        }

        [[nodiscard]]
        constexpr bool isTriangleAligned() const noexcept
        {
            return firstIndex % 3 == 0 &&
                indexCount % 3 == 0;
        }

        [[nodiscard]]
        constexpr bool isWithin(
            std::size_t totalIndexCount) const noexcept
        {
            return firstIndex <= totalIndexCount &&
                indexCount <= totalIndexCount - firstIndex;
        }

        constexpr bool operator==(
            const MeshSection&) const noexcept = default;
    };
}