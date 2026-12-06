#pragma once

#include <cstdint>

namespace wow::assets
{
    enum class BlendMode : std::uint8_t
    {
        Unknown = 0,

        Opaque,
        Masked,
        AlphaBlend,
        Additive,
        AlphaAdditive,
        Modulate,
        Modulate2x,
        BlendAdd
    };
}