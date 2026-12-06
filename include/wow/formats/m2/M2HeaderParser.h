#pragma once

#include <cstddef>
#include <span>

#include "wow/core/Result.h"
#include "wow/formats/m2/M2Header.h"

namespace wow::formats::m2
{
    class M2HeaderParser
    {
    public:
        [[nodiscard]]
        static core::Result<M2Header> parse(
            std::span<const std::byte> modelData);
    };
}