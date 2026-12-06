#pragma once

#include <wow/core/Result.h>
#include <wow/assets/Image.h>

#include <cstddef>
#include <filesystem>
#include <vector>

namespace wow::formats::tga
{
    class TgaWriter
    {
    public:

        [[nodiscard]]
        static core::Result<std::vector<std::byte>> encode(
            const assets::Image& image
        );

        [[nodiscard]]
        static core::Result<void> write(
            const assets::Image& image,
            const std::filesystem::path& path
        );
    };
}