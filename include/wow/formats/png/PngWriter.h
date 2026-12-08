#pragma once

#include <filesystem>
#include <ostream>

#include "wow/core/Result.h"
#include "wow/assets/Image.h"

namespace wow::formats::png
{
    /// Writes RGBA8 images as PNG (8-bit RGBA, no interlacing).
    ///
    /// Uses uncompressed ("stored") deflate blocks so the library needs no
    /// zlib dependency. Files are larger than a compressing encoder would
    /// produce but are valid PNGs readable by every viewer and by glTF.
    class PngWriter
    {
    public:

        [[nodiscard]]
        static core::Result<void> write(
            const assets::Image& image,
            std::ostream& output);

        [[nodiscard]]
        static core::Result<void> write(
            const assets::Image& image,
            const std::filesystem::path& path);
    };
}
