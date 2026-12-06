#pragma once

#include "wow/assets/TextureAddressMode.h"

namespace wow::assets
{
    struct TextureSamplerState
    {
        TextureAddressMode addressU = TextureAddressMode::Clamp;
        TextureAddressMode addressV = TextureAddressMode::Clamp;

        constexpr bool operator==(const TextureSamplerState&) const noexcept = default;
    };
}