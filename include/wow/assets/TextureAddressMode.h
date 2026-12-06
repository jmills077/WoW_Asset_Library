#pragma once

#include <cstdint>

namespace wow::assets
{
    enum class TextureAddressMode : std::uint8_t
    {
        Clamp,
        Repeat
    };
}