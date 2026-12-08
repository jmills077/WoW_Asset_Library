#pragma once

#include <cstddef>
#include <filesystem>
#include <span>

#include "wow/core/Result.h"
#include "wow/assets/Image.h"

namespace wow::loaders
{
    struct LoadedTexture
    {
        assets::Image image;

        // Size of the encoded source file in bytes.
        std::size_t sourceSize = 0;
    };

    /// Loads a BLP texture and decodes its top mipmap to RGBA8.
    ///
    /// This is the one place exporters (and later a runtime) turn texture
    /// bytes into pixels, so decoding is not duplicated per output format.
    /// Error messages are prefixed with the failing stage:
    /// "file loading", "BLP parsing" or "BLP decoding".
    class TextureLoader
    {
    public:

        [[nodiscard]]
        static core::Result<LoadedTexture> loadBlp(
            std::span<const std::byte> data);

        [[nodiscard]]
        static core::Result<LoadedTexture> loadBlp(
            const std::filesystem::path& path);
    };
}
