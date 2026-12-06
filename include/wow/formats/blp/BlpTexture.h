#pragma once

#include <wow/assets/TextureFormat.h>
#include <wow/core/Result.h>
#include <wow/formats/blp/BlpHeader.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace wow::formats::blp
{
    class BlpParser;

    struct BlpMipmap
    {
        std::uint32_t level = 0;

        std::uint32_t width = 0;
        std::uint32_t height = 0;

        std::size_t offset = 0;
        std::size_t size = 0;
    };

    class BlpTexture
    {
    public:

        [[nodiscard]]
        const BlpHeader& header() const noexcept;

        [[nodiscard]]
        assets::TextureFormat format() const noexcept;

        [[nodiscard]]
        std::uint32_t width() const noexcept;

        [[nodiscard]]
        std::uint32_t height() const noexcept;

        [[nodiscard]]
        std::size_t mipmapCount() const noexcept;

        [[nodiscard]]
        std::span<const BlpMipmap>
            mipmaps() const noexcept;

        [[nodiscard]]
        std::span<const std::byte>
            data() const noexcept;

        [[nodiscard]]
        std::size_t dataSize() const noexcept;

        [[nodiscard]]
        core::Result<std::span<const std::byte>>
            mipmapData(std::size_t level) const;

    private:

        friend class BlpParser;

        BlpTexture(
            BlpHeader header,
            assets::TextureFormat format,
            std::vector<BlpMipmap> mipmaps,
            std::vector<std::byte> data
        );

        BlpHeader m_header;

        assets::TextureFormat m_format =
            assets::TextureFormat::Unknown;

        std::vector<BlpMipmap> m_mipmaps;

        std::vector<std::byte> m_data;
    };
}