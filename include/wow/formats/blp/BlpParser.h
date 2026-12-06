#pragma once

#include <wow/core/Result.h>
#include <wow/formats/blp/BlpHeader.h>
#include <wow/formats/blp/BlpTexture.h>

#include <cstddef>
#include <span>

namespace wow::formats::blp
{
    class BlpParser
    {
    public:

        [[nodiscard]]
        static core::Result<BlpHeader> parseHeader(
            std::span<const std::byte> data
        );

        [[nodiscard]]
        static core::Result<BlpTexture> parse(
            std::span<const std::byte> data
        );
    };
}