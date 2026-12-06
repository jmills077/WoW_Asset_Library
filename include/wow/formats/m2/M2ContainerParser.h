#pragma once

#include <cstddef>
#include <span>

#include "wow/core/Result.h"
#include "wow/formats/m2/M2Container.h"

namespace wow::formats::m2
{
    class M2ContainerParser
    {
    public:
        [[nodiscard]]
        static core::Result<M2Container> parse(
            std::span<const std::byte> data);
    };
}