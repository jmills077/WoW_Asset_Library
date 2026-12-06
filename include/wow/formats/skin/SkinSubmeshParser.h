#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"

#include "wow/formats/m2/M2Array.h"

#include "wow/formats/skin/SkinSubmesh.h"

namespace wow::formats::skin
{
    class SkinSubmeshParser
    {
    public:
        [[nodiscard]]
        static core::Result<SkinSubmesh> read(
            io::BinaryReader& reader);

        [[nodiscard]]
        static core::Result<std::vector<SkinSubmesh>>
            parse(
                std::span<const std::byte> data,
                const m2::M2Array& descriptor);
    };
}