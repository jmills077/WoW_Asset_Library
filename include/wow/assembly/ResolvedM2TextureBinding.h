#pragma once

#include <cstddef>
#include <cstdint>

#include "wow/assets/TextureBinding.h"
#include "wow/assembly/M2TextureResolver.h"

namespace wow::assembly
{
    struct ResolvedM2TextureBinding
    {
        assets::TextureBinding binding{};

        std::size_t textureLookupIndex = 0;
        std::uint16_t textureIndex = 0;

        ResolvedM2Texture resolvedTexture{};

        [[nodiscard]]
        bool isFullyResolved() const noexcept
        {
            return resolvedTexture.isFullyResolved() &&
                binding.hasKnownCoordinates();
        }

        bool operator==(
            const ResolvedM2TextureBinding&) const = default;
    };
}