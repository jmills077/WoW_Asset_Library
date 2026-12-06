#pragma once

#include <cstdint>

namespace wow::formats::skin
{
    struct SkinTextureUnit
    {
        std::uint8_t flags = 0;

        std::int8_t priority = 0;

        std::uint16_t shaderId = 0;

        std::uint16_t skinSectionIndex = 0;

        std::uint16_t flags2 = 0;

        std::uint16_t colorIndex = 0;

        std::uint16_t materialIndex = 0;

        std::uint16_t materialLayer = 0;

        std::uint16_t textureCount = 0;

        std::uint16_t textureComboIndex = 0;

        std::uint16_t textureCoordComboIndex = 0;

        std::uint16_t textureWeightComboIndex = 0;

        std::uint16_t textureTransformComboIndex = 0;

        constexpr bool operator==(
            const SkinTextureUnit&) const noexcept = default;
    };
}