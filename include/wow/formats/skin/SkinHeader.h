#pragma once

#include <cstddef>
#include <cstdint>

#include "wow/io/FourCC.h"
#include "wow/formats/m2/M2Array.h"

namespace wow::formats::skin
{
    inline constexpr io::FourCC SkinHeaderMagic{ "SKIN" };

    inline constexpr std::size_t SkinHeaderSize = 56;

    inline constexpr std::size_t
        SkinVertexLookupRecordSize = 2;

    inline constexpr std::size_t
        SkinTriangleIndexRecordSize = 2;

    inline constexpr std::size_t
        SkinBoneIndexRecordSize = 4;

    inline constexpr std::size_t
        SkinSubmeshRecordSize = 48;

    inline constexpr std::size_t
        SkinTextureUnitRecordSize = 24;

    struct SkinHeader
    {
        io::FourCC magic;

        m2::M2Array vertexLookup;
        m2::M2Array triangleIndices;
        m2::M2Array boneIndices;
        m2::M2Array submeshes;
        m2::M2Array textureUnits;

        std::uint32_t boneCount = 0;

        m2::M2Array shadowBatches;

        [[nodiscard]]
        constexpr std::size_t headerSize() const noexcept
        {
            return SkinHeaderSize;
        }
    };
}