#pragma once

#include <cstdint>

namespace wow::assets
{
    enum class TextureCoordinateSource : std::uint8_t
    {
        Unknown = 0,
        ConstantZero,
        UV0,
        UV1,
        Environment
    };
}