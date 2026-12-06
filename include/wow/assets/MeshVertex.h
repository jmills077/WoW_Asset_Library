#pragma once

#include <array>
#include <cstddef>

#include "wow/math/Vector2.h"
#include "wow/math/Vector3.h"

namespace wow::assets
{
    inline constexpr std::size_t
        MeshTextureCoordinateCount = 2;

    struct MeshVertex
    {
        math::Vector3 position;

        math::Vector3 normal;

        std::array<
            math::Vector2,
            MeshTextureCoordinateCount
        > textureCoordinates{};

        constexpr bool operator==(
            const MeshVertex&) const noexcept = default;
    };
}