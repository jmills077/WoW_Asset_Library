#pragma once

#include <wow/core/Result.h>
#include <wow/assets/Image.h>
#include <wow/formats/blp/BlpTexture.h>

#include <cstddef>

namespace wow::formats::blp
{
    class BlpDecoder
    {
    public:

        [[nodiscard]]
        static core::Result<assets::Image> decodeMipmap(
            const BlpTexture& texture,
            std::size_t level = 0
        );
    };
}