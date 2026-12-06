#pragma once

#include "wow/assets/BlendMode.h"

namespace wow::assets
{
    struct MaterialState
    {
        BlendMode blendMode = BlendMode::Opaque;

        bool twoSided = false;
        bool unlit = false;

        bool depthTest = true;
        bool depthWrite = true;

        [[nodiscard]]
        constexpr bool hasKnownBlendMode() const noexcept
        {
            return blendMode != BlendMode::Unknown;
        }

        [[nodiscard]]
        constexpr bool usesAlphaTest() const noexcept
        {
            return blendMode == BlendMode::Masked;
        }

        [[nodiscard]]
        constexpr bool usesFramebufferBlending()
            const noexcept
        {
            switch (blendMode)
            {
            case BlendMode::AlphaBlend:
            case BlendMode::Additive:
            case BlendMode::AlphaAdditive:
            case BlendMode::Modulate:
            case BlendMode::Modulate2x:
            case BlendMode::BlendAdd:
                return true;

            default:
                return false;
            }
        }

        constexpr bool operator==(
            const MaterialState&) const noexcept = default;
    };
}