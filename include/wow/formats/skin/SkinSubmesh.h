#pragma once

#include <cstdint>

#include "wow/math/Vector3.h"

namespace wow::formats::skin
{
    struct SkinSubmesh
    {
        std::uint16_t submeshId = 0;

        std::uint16_t level = 0;

        std::uint16_t vertexStart = 0;

        std::uint16_t vertexCount = 0;

        std::uint16_t triangleStart = 0;

        std::uint16_t triangleCount = 0;

        std::uint16_t boneCount = 0;

        std::uint16_t boneStart = 0;

        std::uint16_t boneInfluences = 0;

        std::uint16_t centerBoneIndex = 0;

        math::Vector3 centerPosition;

        math::Vector3 sortCenterPosition;

        float sortRadius = 0.0f;

        constexpr bool operator==(
            const SkinSubmesh&) const noexcept = default;
    };
}