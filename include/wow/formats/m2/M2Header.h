#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "wow/io/FourCC.h"
#include "wow/math/BoundingBox.h"
#include "wow/formats/m2/M2Array.h"

namespace wow::formats::m2
{
    inline constexpr io::FourCC M2HeaderMagic{ "MD20" };

    inline constexpr std::uint32_t M2SupportedVersion = 272;

    inline constexpr std::size_t M2BaseHeaderSize = 304;
    inline constexpr std::size_t M2ExtendedHeaderSize = 312;

    inline constexpr std::uint32_t
        M2FlagUseTextureCombinerCombos = 0x08u;

    struct M2Header
    {
        io::FourCC magic;
        std::uint32_t version = 0;

        M2Array nameDescriptor;
        std::string name;

        std::uint32_t globalFlags = 0;

        M2Array globalSequences;
        M2Array animations;
        M2Array animationLookup;

        M2Array bones;
        M2Array keyBoneLookup;

        M2Array vertices;

        std::uint32_t skinProfileCount = 0;

        M2Array colors;
        M2Array textures;
        M2Array textureWeights;
        M2Array textureTransforms;

        M2Array replaceableTextureLookup;

        M2Array materials;

        M2Array boneLookup;
        M2Array textureLookup;
        M2Array textureCoordinateLookup;
        M2Array textureWeightLookup;
        M2Array textureTransformLookup;

        math::BoundingBox boundingBox;
        float boundingSphereRadius = 0.0f;

        math::BoundingBox collisionBox;
        float collisionSphereRadius = 0.0f;

        M2Array collisionIndices;
        M2Array collisionVertices;
        M2Array collisionNormals;

        M2Array attachments;
        M2Array attachmentLookup;

        M2Array events;
        M2Array lights;

        M2Array cameras;
        M2Array cameraLookup;

        M2Array ribbonEmitters;
        M2Array particleEmitters;

        std::optional<M2Array> textureCombinerCombos;

        [[nodiscard]]
        constexpr bool hasTextureCombinerCombos()
            const noexcept
        {
            return
                (globalFlags &
                    M2FlagUseTextureCombinerCombos) != 0;
        }

        [[nodiscard]]
        constexpr std::size_t headerSize()
            const noexcept
        {
            return hasTextureCombinerCombos()
                ? M2ExtendedHeaderSize
                : M2BaseHeaderSize;
        }
    };
}