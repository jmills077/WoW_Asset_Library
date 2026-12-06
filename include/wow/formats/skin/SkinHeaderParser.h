#pragma once

#include <cstddef>
#include <span>

#include "wow/core/Result.h"
#include "wow/formats/skin/SkinHeader.h"

namespace wow::formats::skin
{
    class SkinHeaderParser
    {
    public:
        [[nodiscard]]
        static core::Result<SkinHeader> parse(
            std::span<const std::byte> data);
    };
}