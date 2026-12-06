#pragma once

#include <cstdint>
#include <span>

#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/M2Vertex.h"
#include "wow/formats/m2/M2Material.h"
#include "wow/formats/m2/M2Texture.h"

#include "wow/formats/skin/SkinTopology.h"
#include "wow/formats/skin/SkinSubmesh.h"
#include "wow/formats/skin/SkinTextureUnit.h"

namespace wow::assembly
{
    struct M2ModelAssemblyInput
    {
        const formats::m2::M2Header& header;

        std::span<const formats::m2::M2Vertex> vertices;

        const formats::skin::SkinTopology& topology;

        std::span<const formats::skin::SkinSubmesh> submeshes;
        std::span<const formats::skin::SkinTextureUnit> textureUnits;
        std::span<const formats::m2::M2Material> materials;
        std::span<const formats::m2::M2Texture> textures;
        std::span<const std::uint16_t> textureLookup;
        std::span<const std::uint32_t> textureFileIds;
    };
}