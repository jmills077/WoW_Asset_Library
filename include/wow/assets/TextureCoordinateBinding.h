#pragma once

#include "wow/assets/TextureCoordinateSource.h"
#include "wow/assets/TextureTransformSlot.h"

namespace wow::assets
{
    struct TextureCoordinateBinding
    {
        TextureCoordinateSource source =
            TextureCoordinateSource::Unknown;

        TextureTransformSlot transformSlot =
            TextureTransformSlot::None;

        [[nodiscard]]
        constexpr bool hasKnownSource() const noexcept
        {
            switch (source)
            {
            case TextureCoordinateSource::ConstantZero:
            case TextureCoordinateSource::UV0:
            case TextureCoordinateSource::UV1:
            case TextureCoordinateSource::Environment:
                return true;

            default:
                return false;
            }
        }

        [[nodiscard]]
        constexpr bool usesVertexUV() const noexcept
        {
            return source == TextureCoordinateSource::UV0 ||
                source == TextureCoordinateSource::UV1;
        }

        [[nodiscard]]
        constexpr bool usesGeneratedCoordinates() const noexcept
        {
            return source ==
                TextureCoordinateSource::Environment;
        }

        [[nodiscard]]
        constexpr bool usesTextureTransform() const noexcept
        {
            return transformSlot ==
                TextureTransformSlot::First ||
                transformSlot ==
                TextureTransformSlot::Second;
        }

        constexpr bool operator==(
            const TextureCoordinateBinding&) const noexcept =
            default;
    };
}