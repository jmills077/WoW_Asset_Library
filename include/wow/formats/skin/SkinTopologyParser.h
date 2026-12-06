#pragma once

#include <cstddef>
#include <span>

#include "wow/core/Result.h"
#include "wow/formats/skin/SkinHeader.h"
#include "wow/formats/skin/SkinTopology.h"

namespace wow::formats::skin
{
    class SkinTopologyParser
    {
    public:
        [[nodiscard]]
        static core::Result<SkinTopology> parse(
            std::span<const std::byte> data,
            const SkinHeader& header);
    };
}