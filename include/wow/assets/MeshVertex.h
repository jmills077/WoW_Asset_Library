#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "wow/math/Vector2.h"
#include "wow/math/Vector3.h"

namespace wow::assets
{
    inline constexpr std::size_t
        MeshTextureCoordinateCount = 2;

    inline constexpr std::size_t
        MeshBoneInfluenceCount = 4;

    struct MeshVertex
    {
        math::Vector3 position;

        math::Vector3 normal;

        std::array<
            math::Vector2,
            MeshTextureCoordinateCount
        > textureCoordinates{};

        // Skinning data. Indices refer to the model's bone list and
        // weights are normalised bytes (they sum to 255 for skinned
        // vertices). A rigid vertex uses { 255, 0, 0, 0 } on bone 0.
        std::array<
            std::uint8_t,
            MeshBoneInfluenceCount
        > boneIndices{};

        std::array<
            std::uint8_t,
            MeshBoneInfluenceCount
        > boneWeights{};

        constexpr bool operator==(
            const MeshVertex&) const noexcept = default;
    };
}
