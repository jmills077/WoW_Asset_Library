#pragma once

#include <wow/assets/Rgba8.h>
#include <wow/assets/TextureFormat.h>
#include <wow/core/Result.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace wow::assets
{
    class Image
    {
    public:

        [[nodiscard]]
        static core::Result<Image> create(
            std::uint32_t width,
            std::uint32_t height
        );

        [[nodiscard]]
        std::uint32_t width() const noexcept;

        [[nodiscard]]
        std::uint32_t height() const noexcept;

        [[nodiscard]]
        TextureFormat format() const noexcept;

        [[nodiscard]]
        std::size_t pixelCount() const noexcept;

        [[nodiscard]]
        std::size_t dataSize() const noexcept;

        [[nodiscard]]
        std::span<Rgba8> pixels() noexcept;

        [[nodiscard]]
        std::span<const Rgba8>
            pixels() const noexcept;

        [[nodiscard]]
        std::span<const std::byte>
            data() const noexcept;

    private:

        Image(
            std::uint32_t width,
            std::uint32_t height,
            std::vector<Rgba8> pixels
        );

        std::uint32_t m_width = 0;
        std::uint32_t m_height = 0;

        std::vector<Rgba8> m_pixels;
    };
}