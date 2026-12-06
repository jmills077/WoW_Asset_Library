#pragma once

#include <cstdint>

namespace wow::assets
{
    enum class TextureTransformSlot : std::uint8_t
    {
        None = 0,
        First,
        Second
    };
}