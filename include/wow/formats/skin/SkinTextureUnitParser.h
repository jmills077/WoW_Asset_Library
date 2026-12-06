#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"

#include "wow/formats/m2/M2Array.h"
#include "wow/formats/skin/SkinTextureUnit.h"

namespace wow::formats::skin
{
    class SkinTextureUnitParser
    {
    public:
        [[nodiscard]]
        static core::Result<SkinTextureUnit> read(
            io::BinaryReader& reader);

        [[nodiscard]]
        static core::Result<std::vector<SkinTextureUnit>>
            parse(
                std::span<const std::byte> data,
                const m2::M2Array& descriptor);
    };
}