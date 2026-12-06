#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <system_error>
#include <vector>

#include "wow/core/ErrorCode.h"
#include "wow/assets/BlendMode.h"
#include "wow/assets/TextureAddressMode.h"
#include "wow/assets/TextureCoordinateSource.h"

#include "wow/formats/m2/M2Header.h"
#include "wow/formats/skin/SkinHeader.h"

#include "wow/loaders/M2ModelLoader.h"

namespace wow::loaders
{
    namespace
    {
        using Bytes = std::vector<std::byte>;

        void writeUInt16(
            Bytes& data,
            std::size_t offset,
            std::uint16_t value)
        {
            data.at(offset) =
                static_cast<std::byte>(
                    value & 0xFF);

            data.at(offset + 1) =
                static_cast<std::byte>(
                    (value >> 8) & 0xFF);
        }

        void writeUInt32(
            Bytes& data,
            std::size_t offset,
            std::uint32_t value)
        {
            for (std::size_t i = 0; i < 4; ++i)
            {
                data.at(offset + i) =
                    static_cast<std::byte>(
                        (value >> (i * 8)) & 0xFF);
            }
        }

        void writeFloat(
            Bytes& data,
            std::size_t offset,
            float value)
        {
            writeUInt32(
                data,
                offset,
                std::bit_cast<std::uint32_t>(value));
        }

        void writeMagic(
            Bytes& data,
            std::size_t offset,
            const char(&magic)[5])
        {
            for (std::size_t i = 0; i < 4; ++i)
            {
                data.at(offset + i) =
                    static_cast<std::byte>(
                        static_cast<unsigned char>(
                            magic[i]));
            }
        }

        void writeArray(
            Bytes& data,
            std::size_t offset,
            std::uint32_t count,
            std::uint32_t dataOffset)
        {
            writeUInt32(data, offset, count);
            writeUInt32(data, offset + 4, dataOffset);
        }

        void appendChunk(
            Bytes& data,
            const char(&magic)[5],
            std::span<const std::byte> payload)
        {
            const auto offset = data.size();

            data.resize(offset + 8);

            writeMagic(data, offset, magic);

            writeUInt32(
                data,
                offset + 4,
                static_cast<std::uint32_t>(
                    payload.size()));

            data.insert(
                data.end(),
                payload.begin(),
                payload.end());
        }

        constexpr std::size_t M2NameOffset = 304;
        constexpr std::size_t M2VertexOffset = 320;
        constexpr std::size_t M2MaterialOffset = 464;
        constexpr std::size_t M2TextureOffset = 468;
        constexpr std::size_t M2LookupOffset = 484;
        constexpr std::size_t M2FilenameOffset = 486;

        void writeVertex(
            Bytes& data,
            std::size_t offset,
            float x,
            float y,
            float z,
            float u,
            float v)
        {
            // Position.
            writeFloat(data, offset, x);
            writeFloat(data, offset + 4, y);
            writeFloat(data, offset + 8, z);

            // Bone weights.
            data.at(offset + 12) =
                static_cast<std::byte>(255);

            // Normal.
            writeFloat(data, offset + 20, 0.0f);
            writeFloat(data, offset + 24, 0.0f);
            writeFloat(data, offset + 28, 1.0f);

            // UV channel 0.
            writeFloat(data, offset + 32, u);
            writeFloat(data, offset + 36, v);

            // UV channel 1.
            writeFloat(data, offset + 40, 0.25f);
            writeFloat(data, offset + 44, 0.75f);
        }

        Bytes makeLegacyM2()
        {
            constexpr char name[] = "LoaderTest";

            constexpr char filename[] =
                "world/test/sample.blp";

            Bytes data(
                M2FilenameOffset + sizeof(filename));

            // Native M2 header.
            writeMagic(data, 0, "MD20");

            writeUInt32(
                data,
                4,
                formats::m2::M2SupportedVersion);

            // Model name.
            writeArray(
                data,
                8,
                sizeof(name),
                M2NameOffset);

            // Vertex array.
            writeArray(
                data,
                60,
                3,
                M2VertexOffset);

            // Skin profile count.
            writeUInt32(data, 68, 1);

            // Texture array.
            writeArray(
                data,
                80,
                1,
                M2TextureOffset);

            // Material array.
            writeArray(
                data,
                112,
                1,
                M2MaterialOffset);

            // Texture lookup array.
            writeArray(
                data,
                128,
                1,
                M2LookupOffset);

            // Bounding box maximum.
            writeFloat(data, 172, 1.0f);
            writeFloat(data, 176, 1.0f);

            // Model name.
            for (std::size_t i = 0;
                i < sizeof(name);
                ++i)
            {
                data.at(M2NameOffset + i) =
                    static_cast<std::byte>(
                        static_cast<unsigned char>(
                            name[i]));
            }

            // Triangle vertices.
            writeVertex(
                data,
                M2VertexOffset,
                0, 0, 0,
                0, 0);

            writeVertex(
                data,
                M2VertexOffset + 48,
                1, 0, 0,
                1, 0);

            writeVertex(
                data,
                M2VertexOffset + 96,
                0, 1, 0,
                0, 1);

            // Material: masked and two-sided.
            writeUInt16(
                data,
                M2MaterialOffset,
                4);

            writeUInt16(
                data,
                M2MaterialOffset + 2,
                1);

            // Texture type: explicit texture.
            writeUInt32(
                data,
                M2TextureOffset,
                0);

            // Texture flags: repeat U and V.
            writeUInt32(
                data,
                M2TextureOffset + 4,
                3);

            // Texture filename descriptor.
            writeArray(
                data,
                M2TextureOffset + 8,
                sizeof(filename),
                M2FilenameOffset);

            // Texture lookup entry.
            writeUInt16(
                data,
                M2LookupOffset,
                0);

            // Texture filename.
            for (std::size_t i = 0;
                i < sizeof(filename);
                ++i)
            {
                data.at(M2FilenameOffset + i) =
                    static_cast<std::byte>(
                        static_cast<unsigned char>(
                            filename[i]));
            }

            return data;
        }

        Bytes makeChunkedM2()
        {
            const auto modelData =
                makeLegacyM2();

            Bytes data;

            appendChunk(
                data,
                "MD21",
                modelData);

            Bytes skinIds(4);

            writeUInt32(skinIds, 0, 500);

            appendChunk(
                data,
                "SFID",
                skinIds);

            Bytes textureIds(4);

            writeUInt32(textureIds, 0, 100);

            appendChunk(
                data,
                "TXID",
                textureIds);

            return data;
        }

        constexpr std::size_t SkinLookupOffset = 56;
        constexpr std::size_t SkinIndicesOffset = 62;
        constexpr std::size_t SkinBonesOffset = 68;
        constexpr std::size_t SkinSubmeshOffset = 80;
        constexpr std::size_t SkinUnitOffset = 128;

        Bytes makeSkin()
        {
            Bytes data(152);

            writeMagic(data, 0, "SKIN");

            // Vertex lookup descriptor.
            writeArray(
                data,
                4,
                3,
                SkinLookupOffset);

            // Triangle index descriptor.
            writeArray(
                data,
                12,
                3,
                SkinIndicesOffset);

            // Bone index descriptor.
            writeArray(
                data,
                20,
                3,
                SkinBonesOffset);

            // Submesh descriptor.
            writeArray(
                data,
                28,
                1,
                SkinSubmeshOffset);

            // Texture unit descriptor.
            writeArray(
                data,
                36,
                1,
                SkinUnitOffset);

            // Non-identity vertex lookup.
            writeUInt16(
                data,
                SkinLookupOffset,
                2);

            writeUInt16(
                data,
                SkinLookupOffset + 2,
                0);

            writeUInt16(
                data,
                SkinLookupOffset + 4,
                1);

            // Raw triangle indices.
            writeUInt16(
                data,
                SkinIndicesOffset,
                1);

            writeUInt16(
                data,
                SkinIndicesOffset + 2,
                2);

            writeUInt16(
                data,
                SkinIndicesOffset + 4,
                0);

            // Submesh ID.
            writeUInt16(
                data,
                SkinSubmeshOffset,
                7);

            // Vertex count.
            writeUInt16(
                data,
                SkinSubmeshOffset + 6,
                3);

            // Triangle index count.
            writeUInt16(
                data,
                SkinSubmeshOffset + 10,
                3);

            // Texture unit flags.
            data.at(SkinUnitOffset) =
                static_cast<std::byte>(16);

            // Shader ID.
            writeUInt16(
                data,
                SkinUnitOffset + 2,
                16);

            // Color index: no color track.
            writeUInt16(
                data,
                SkinUnitOffset + 8,
                0xFFFF);

            // Texture count.
            writeUInt16(
                data,
                SkinUnitOffset + 14,
                1);

            return data;
        }
    }

    TEST(M2ModelLoaderTests, LoadsLegacyModel)
    {
        const auto result =
            M2ModelLoader::load(
                makeLegacyM2(),
                makeSkin());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.name(),
            "LoaderTest");

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, LoadsChunkedModel)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.name(),
            "LoaderTest");

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, PreservesGeometryCounts)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& model = result.value().model;

        EXPECT_EQ(model.vertexCount(), 3u);
        EXPECT_EQ(model.indexCount(), 3u);
        EXPECT_EQ(model.triangleCount(), 1u);
    }

    TEST(M2ModelLoaderTests, ResolvesTriangleLookup)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto indices =
            result.value().model.mesh().indices();

        ASSERT_EQ(indices.size(), 3u);

        EXPECT_EQ(indices[0], 0u);
        EXPECT_EQ(indices[1], 1u);
        EXPECT_EQ(indices[2], 2u);
    }

    TEST(M2ModelLoaderTests, PreservesVertexAttributes)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto vertices =
            result.value().model.mesh().vertices();

        ASSERT_EQ(vertices.size(), 3u);

        const math::Vector3 expectedPosition
        {
            1, 0, 0
        };

        const math::Vector3 expectedNormal
        {
            0, 0, 1
        };

        const math::Vector2 expectedUV0
        {
            1, 0
        };

        const math::Vector2 expectedUV1
        {
            0.25f, 0.75f
        };

        EXPECT_EQ(
            vertices[1].position,
            expectedPosition);

        EXPECT_EQ(
            vertices[1].normal,
            expectedNormal);

        EXPECT_EQ(
            vertices[1].textureCoordinates[0],
            expectedUV0);

        EXPECT_EQ(
            vertices[1].textureCoordinates[1],
            expectedUV1);
    }

    TEST(M2ModelLoaderTests, PreservesSectionAndBatchCounts)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& model = result.value().model;

        EXPECT_EQ(model.sectionCount(), 1u);
        EXPECT_EQ(model.renderBatchCount(), 1u);
        EXPECT_EQ(model.textureBindingCount(), 1u);
    }

    TEST(M2ModelLoaderTests, UsesSectionIndexInsteadOfSubmeshId)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(resolved.nativeSubmeshes.size(), 1u);

        EXPECT_EQ(
            resolved.nativeSubmeshes[0].submeshId,
            7u);

        EXPECT_EQ(
            resolved.model.renderBatches()[0]
            .sectionIndex,
            0u);
    }

    TEST(M2ModelLoaderTests, MatchesNativeBounds)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().boundsMatchNativeHeader());
    }

    TEST(M2ModelLoaderTests, ResolvesLegacyTextureFilename)
    {
        const auto result =
            M2ModelLoader::load(
                makeLegacyM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(resolved.textureCount(), 1u);

        const auto& reference =
            resolved.resolvedTextures[0].reference;

        EXPECT_FALSE(reference.hasFileDataId());

        EXPECT_EQ(
            reference.filename,
            "world/test/sample.blp");
    }

    TEST(M2ModelLoaderTests, ResolvesChunkedTextureFileId)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(resolved.textureCount(), 1u);

        EXPECT_EQ(
            resolved.resolvedTextures[0]
            .reference.fileDataId,
            100u);

        ASSERT_EQ(
            resolved.nativeTextureFileIds.size(),
            1u);

        EXPECT_EQ(
            resolved.nativeTextureFileIds[0],
            100u);
    }

    TEST(M2ModelLoaderTests, ResolvesMaterialState)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto batches =
            result.value().model.renderBatches();

        ASSERT_EQ(batches.size(), 1u);

        EXPECT_EQ(
            batches[0].material.blendMode,
            assets::BlendMode::Masked);

        EXPECT_TRUE(
            batches[0].material.twoSided);
    }

    TEST(M2ModelLoaderTests, ResolvesShaderSelection)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& batches =
            result.value().resolvedRenderBatches;

        ASSERT_EQ(batches.size(), 1u);

        EXPECT_EQ(
            batches[0].shaderSelection.vertexShader,
            assembly::M2VertexShader::Diffuse_T1);

        EXPECT_EQ(
            batches[0].shaderSelection.pixelShader,
            assembly::M2PixelShader::Combiners_Mod);
    }

    TEST(M2ModelLoaderTests, ResolvesTextureBinding)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto batches =
            result.value().model.renderBatches();

        ASSERT_EQ(batches.size(), 1u);
        ASSERT_EQ(batches[0].textureBindingCount(), 1u);

        const auto& binding =
            batches[0].textureBindings[0];

        EXPECT_EQ(
            binding.reference.fileDataId,
            100u);

        EXPECT_EQ(
            binding.coordinates.source,
            assets::TextureCoordinateSource::UV0);

        EXPECT_EQ(
            binding.sampler.addressU,
            assets::TextureAddressMode::Repeat);

        EXPECT_EQ(
            binding.sampler.addressV,
            assets::TextureAddressMode::Repeat);

        EXPECT_TRUE(binding.effectivePreviewUsage.rgb);
        EXPECT_TRUE(binding.effectivePreviewUsage.alpha);
    }

    TEST(M2ModelLoaderTests, LegacyAndChunkedGeometryMatch)
    {
        const auto legacy =
            M2ModelLoader::load(
                makeLegacyM2(),
                makeSkin());

        const auto chunked =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(legacy);
        ASSERT_TRUE(chunked);

        const auto& first =
            legacy.value().model.mesh();

        const auto& second =
            chunked.value().model.mesh();

        ASSERT_EQ(
            first.vertexCount(),
            second.vertexCount());

        ASSERT_EQ(
            first.indexCount(),
            second.indexCount());

        for (std::size_t i = 0;
            i < first.vertexCount();
            ++i)
        {
            EXPECT_EQ(
                first.vertices()[i],
                second.vertices()[i]);
        }

        for (std::size_t i = 0;
            i < first.indexCount();
            ++i)
        {
            EXPECT_EQ(
                first.indices()[i],
                second.indices()[i]);
        }
    }

    TEST(M2ModelLoaderTests, OwnsDataAfterBinaryInputsAreDestroyed)
    {
        const auto result = []
            {
                const auto m2 = makeChunkedM2();
                const auto skin = makeSkin();

                return M2ModelLoader::load(m2, skin);
            }();

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        EXPECT_EQ(
            resolved.model.name(),
            "LoaderTest");

        EXPECT_EQ(resolved.model.vertexCount(), 3u);
        EXPECT_EQ(resolved.model.triangleCount(), 1u);

        ASSERT_EQ(resolved.textureCount(), 1u);

        EXPECT_EQ(
            resolved.resolvedTextures[0]
            .reference.fileDataId,
            100u);

        EXPECT_TRUE(
            resolved.areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, RejectsEmptyM2)
    {
        const auto result =
            M2ModelLoader::load(
                Bytes{},
                makeSkin());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 container parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidM2Magic)
    {
        auto m2 = makeLegacyM2();

        writeMagic(m2, 0, "FAIL");

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);
    }

    TEST(M2ModelLoaderTests, RejectsUnsupportedM2Version)
    {
        auto m2 = makeLegacyM2();

        writeUInt32(m2, 4, 999);

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedVersion);

        EXPECT_NE(
            result.error().message.find(
                "M2 header parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidVertexArrayOffset)
    {
        auto m2 = makeLegacyM2();

        writeUInt32(m2, 64, 10000);

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 header parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidTextureFilenameOffset)
    {
        auto m2 = makeLegacyM2();

        writeUInt32(
            m2,
            M2TextureOffset + 12,
            10000);

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 texture parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsTruncatedChunkedM2)
    {
        auto m2 = makeChunkedM2();

        m2.pop_back();

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 container parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsEmptySkin)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                Bytes{});

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "SKIN header parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidSkinMagic)
    {
        auto skin = makeSkin();

        writeMagic(skin, 0, "FAIL");

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidSkinArrayOffset)
    {
        auto skin = makeSkin();

        writeUInt32(skin, 8, 10000);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "SKIN header parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidRawTriangleIndex)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinIndicesOffset,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "SKIN topology parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsIncompleteTriangle)
    {
        auto skin = makeSkin();

        writeUInt32(skin, 12, 2);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "SKIN topology parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidM2VertexReference)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinLookupOffset,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 mesh assembly"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidSectionRange)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinSubmeshOffset + 10,
            6);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_NE(
            result.error().message.find(
                "M2 section assembly"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidBatchSection)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 4,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidBatchMaterial)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 10,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidTextureLookup)
    {
        auto m2 = makeLegacyM2();

        writeUInt16(
            m2,
            M2LookupOffset,
            99);

        const auto result =
            M2ModelLoader::load(
                m2,
                makeSkin());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelLoaderTests, PreservesNestedAssemblyContext)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 16,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        const auto& message =
            result.error().message;

        EXPECT_NE(
            message.find("M2 model assembly"),
            std::string::npos);

        EXPECT_NE(
            message.find("M2 render batch resolution"),
            std::string::npos);

        EXPECT_NE(
            message.find("batch 0"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, AllowsUnknownShader)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 2,
            0x8024);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.triangleCount(),
            1u);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            1u);

        EXPECT_FALSE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, AllowsUnknownBlendMode)
    {
        auto m2 = makeLegacyM2();

        writeUInt16(
            m2,
            M2MaterialOffset + 2,
            255);

        const auto result =
            M2ModelLoader::load(
                m2,
                makeSkin());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            1u);
    }

    namespace
    {
        class TemporaryDirectory
        {
        public:
            TemporaryDirectory()
            {
                const auto stamp =
                    std::chrono::steady_clock::now()
                    .time_since_epoch()
                    .count();

                const auto root =
                    std::filesystem::temp_directory_path();

                for (std::size_t i = 0; i < 100; ++i)
                {
                    auto candidate =
                        root /
                        ("wow_model_loader_" +
                            std::to_string(stamp) +
                            "_" +
                            std::to_string(i));

                    if (std::filesystem::create_directory(
                        candidate))
                    {
                        m_path = std::move(candidate);
                        break;
                    }
                }
            }

            ~TemporaryDirectory()
            {
                if (!m_path.empty())
                {
                    std::error_code error;

                    std::filesystem::remove_all(
                        m_path,
                        error);
                }
            }

            TemporaryDirectory(
                const TemporaryDirectory&) = delete;

            TemporaryDirectory& operator=(
                const TemporaryDirectory&) = delete;

            const std::filesystem::path&
                path() const noexcept
            {
                return m_path;
            }

        private:
            std::filesystem::path m_path;
        };

        bool writeFile(
            const std::filesystem::path& path,
            std::span<const std::byte> data)
        {
            std::ofstream output(
                path,
                std::ios::binary);

            if (!output)
            {
                return false;
            }

            output.write(
                reinterpret_cast<const char*>(
                    data.data()),
                static_cast<std::streamsize>(
                    data.size()));

            output.close();

            return static_cast<bool>(output);
        }
    }

    TEST(M2ModelLoaderTests, LoadsModelFromFilesystem)
    {
        const TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto m2Path =
            directory.path() / "model.m2";

        const auto skinPath =
            directory.path() / "model00.skin";

        ASSERT_TRUE(
            writeFile(m2Path, makeChunkedM2()));

        ASSERT_TRUE(
            writeFile(skinPath, makeSkin()));

        const auto result =
            M2ModelLoader::load(m2Path, skinPath);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.name(),
            "LoaderTest");

        EXPECT_EQ(
            result.value().model.triangleCount(),
            1u);

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, RejectsMissingM2File)
    {
        const TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto m2Path =
            directory.path() / "missing.m2";

        const auto skinPath =
            directory.path() / "model00.skin";

        ASSERT_TRUE(
            writeFile(skinPath, makeSkin()));

        const auto result =
            M2ModelLoader::load(m2Path, skinPath);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_NE(
            result.error().message.find(
                "M2 file loading"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsMissingSkinFile)
    {
        const TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto m2Path =
            directory.path() / "model.m2";

        const auto skinPath =
            directory.path() / "missing.skin";

        ASSERT_TRUE(
            writeFile(m2Path, makeChunkedM2()));

        const auto result =
            M2ModelLoader::load(m2Path, skinPath);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_NE(
            result.error().message.find(
                "SKIN file loading"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, PropagatesInvalidFileContents)
    {
        const TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto m2Path =
            directory.path() / "model.m2";

        const auto skinPath =
            directory.path() / "model00.skin";

        auto m2 = makeLegacyM2();

        writeMagic(m2, 0, "FAIL");

        ASSERT_TRUE(writeFile(m2Path, m2));
        ASSERT_TRUE(writeFile(skinPath, makeSkin()));

        const auto result =
            M2ModelLoader::load(m2Path, skinPath);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);

        EXPECT_NE(
            result.error().message.find(
                "M2 container parsing"),
            std::string::npos);
    }
}