#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "wow/formats/m2/M2Array.h"

namespace wow::formats::m2
{
    inline constexpr std::size_t
        M2TextureRecordSize = 16;

    struct M2Texture
    {
        std::uint32_t type = 0;

        std::uint32_t flags = 0;

        M2Array filenameDescriptor;

        std::string filename;

        bool operator==(
            const M2Texture&) const = default;
    };
}