#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "wow/io/FourCC.h"

namespace wow::formats::blp
{
    inline constexpr io::FourCC Blp2Magic{ "BLP2" };

    inline constexpr std::size_t BlpMaxMipmaps = 16;
    inline constexpr std::size_t BlpPaletteEntries = 256;

    inline constexpr std::size_t Blp2HeaderSize = 148;
    inline constexpr std::size_t Blp2PaletteSize = 1024;

    inline constexpr std::size_t Blp2DataOffset =
        Blp2HeaderSize + Blp2PaletteSize;

    enum class BlpContentType : std::uint32_t
    {
        Jpeg = 0,
        Direct = 1
    };

    enum class BlpEncoding : std::uint8_t
    {
        Palettized = 1,
        Dxt = 2,
        Bgra = 3
    };

    struct BlpHeader
    {
        io::FourCC magic{};

        BlpContentType type{};

        BlpEncoding encoding{};

        std::uint8_t alphaDepth = 0;
        std::uint8_t alphaEncoding = 0;
        std::uint8_t hasMipmaps = 0;

        std::uint32_t width = 0;
        std::uint32_t height = 0;

        std::array<std::uint32_t, BlpMaxMipmaps>
            mipmapOffsets{};

        std::array<std::uint32_t, BlpMaxMipmaps>
            mipmapSizes{};

        std::array<std::uint32_t, BlpPaletteEntries>
            palette{};

        [[nodiscard]]
        std::size_t mipmapCount() const noexcept
        {
            std::size_t count = 0;

            for (const auto offset : mipmapOffsets)
            {
                if (offset != 0)
                {
                    ++count;
                }
            }

            return count;
        }
    };
}