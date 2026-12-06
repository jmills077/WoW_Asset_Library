#pragma once

#include <cstdint>

namespace wow::assets
{
    enum class TextureFormat : std::uint8_t
    {
        Unknown = 0,

        Indexed8,

        BC1,
        BC2,
        BC3,

        BGRA8,
        RGBA8
    };
}