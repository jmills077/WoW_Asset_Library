
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace wow::regression
{
    // ---------------------------------------------------------
    // Native resources
    // ---------------------------------------------------------

    struct NativeResourceSnapshot
    {
        std::string relativePath;
        std::string resourceType;

        std::optional<std::uint32_t> fileDataId;

        std::uint64_t sizeBytes = 0;
        std::string checksum;

        bool operator==(
            const NativeResourceSnapshot&) const = default;
    };

    // ---------------------------------------------------------
    // Geometry
    // ---------------------------------------------------------

    struct MeshSectionSnapshot
    {
        std::uint32_t firstIndex = 0;
        std::uint32_t indexCount = 0;

        bool operator==(
            const MeshSectionSnapshot&) const = default;
    };

    struct GeometrySnapshot
    {
        std::uint64_t vertexCount = 0;
        std::uint64_t indexCount = 0;
        std::uint64_t triangleCount = 0;

        std::array<float, 3> boundsMin{};
        std::array<float, 3> boundsMax{};

        std::string positionsChecksum;
        std::string normalsChecksum;
        std::string uv0Checksum;
        std::string uv1Checksum;
        std::string indicesChecksum;

        std::vector<MeshSectionSnapshot> sections;

        bool operator==(
            const GeometrySnapshot&) const = default;
    };

    // ---------------------------------------------------------
    // Material state
    // ---------------------------------------------------------

    struct MaterialStateSnapshot
    {
        std::string blendMode;

        bool twoSided = false;
        bool unlit = false;

        bool depthTest = true;
        bool depthWrite = true;

        bool operator==(
            const MaterialStateSnapshot&) const = default;
    };

    // ---------------------------------------------------------
    // Texture binding
    // ---------------------------------------------------------

    struct TextureCoordinateSnapshot
    {
        std::string source;
        std::string transformSlot;

        bool operator==(
            const TextureCoordinateSnapshot&) const = default;
    };

    struct TextureChannelUsageSnapshot
    {
        bool rgb = false;
        bool alpha = false;

        bool operator==(
            const TextureChannelUsageSnapshot&) const = default;
    };

    struct TextureBindingSnapshot
    {
        std::uint32_t slot = 0;

        std::optional<std::uint32_t> fileDataId;
        std::string filename;

        std::string addressU;
        std::string addressV;

        TextureCoordinateSnapshot coordinates;

        TextureChannelUsageSnapshot diffuseUsage;
        TextureChannelUsageSnapshot discardAlphaUsage;
        TextureChannelUsageSnapshot specularUsage;

        TextureChannelUsageSnapshot effectivePreviewUsage;

        bool operator==(
            const TextureBindingSnapshot&) const = default;
    };

    // ---------------------------------------------------------
    // Shader information
    // ---------------------------------------------------------

    struct ShaderDependenciesSnapshot
    {
        std::uint8_t textureRgbMask = 0;
        std::uint8_t textureAlphaMask = 0;
        std::uint8_t textureWeightMask = 0;

        bool operator==(
            const ShaderDependenciesSnapshot&) const = default;
    };

    struct ShaderSnapshot
    {
        std::uint16_t nativeShaderId = 0;
        std::uint16_t textureCount = 0;

        std::string vertexShader;
        std::string pixelShader;

        bool edgeFade = false;

        std::array<TextureCoordinateSnapshot, 3>
            vertexCoordinates{};

        std::array<std::uint8_t, 4>
            pixelCoordinateOutputs{};

        ShaderDependenciesSnapshot diffuse;
        ShaderDependenciesSnapshot discardAlpha;
        ShaderDependenciesSnapshot specular;

        ShaderDependenciesSnapshot allDependencies;
        ShaderDependenciesSnapshot effectivePreviewDependencies;

        bool canDiscard = false;

        bool operator==(
            const ShaderSnapshot&) const = default;
    };

    // ---------------------------------------------------------
    // Render batches
    // ---------------------------------------------------------

    struct RenderBatchSnapshot
    {
        std::uint64_t nativeBatchIndex = 0;
        std::uint32_t sectionIndex = 0;

        std::int8_t priority = 0;
        std::uint16_t materialLayer = 0;

        MaterialStateSnapshot material;
        ShaderSnapshot shader;

        std::vector<TextureBindingSnapshot> textureBindings;

        bool fullyResolved = false;

        std::uint8_t undeclaredCalculationTextureMask = 0;
        std::uint8_t undeclaredPreviewTextureMask = 0;

        bool operator==(
            const RenderBatchSnapshot&) const = default;
    };

    // ---------------------------------------------------------
    // Decoded textures
    // ---------------------------------------------------------

    struct MipmapSnapshot
    {
        std::uint32_t level = 0;

        std::uint32_t width = 0;
        std::uint32_t height = 0;

        std::uint64_t decodedSizeBytes = 0;

        std::string pixelChecksum;

        bool operator==(
            const MipmapSnapshot&) const = default;
    };

    struct TextureSnapshot
    {
        std::optional<std::uint32_t> fileDataId;

        std::string relativePath;

        std::string magic;
        std::string contentType;
        std::string encoding;

        std::uint8_t alphaDepth = 0;
        std::uint8_t alphaEncoding = 0;
        std::uint8_t hasMipmaps = 0;

        std::uint32_t width = 0;
        std::uint32_t height = 0;

        std::vector<MipmapSnapshot> mipmaps;

        bool operator==(
            const TextureSnapshot&) const = default;
    };

    // ---------------------------------------------------------
    // Exported files
    // ---------------------------------------------------------

    struct ExportedFileSnapshot
    {
        std::string relativePath;
        std::string fileType;

        std::uint64_t sizeBytes = 0;
        std::string checksum;

        bool operator==(
            const ExportedFileSnapshot&) const = default;
    };

    struct ExportSnapshot
    {
        std::vector<ExportedFileSnapshot> files;

        bool operator==(
            const ExportSnapshot&) const = default;
    };

    // ---------------------------------------------------------
    // Complete regression snapshot
    // ---------------------------------------------------------

    struct RegressionSnapshot
    {
        static constexpr std::uint32_t kSchemaVersion = 1;

        std::uint32_t schemaVersion = kSchemaVersion;

        std::string checksumAlgorithm = "fnv1a64";

        std::string assetName;
        std::string modelRelativePath;

        std::vector<NativeResourceSnapshot> nativeResources;

        GeometrySnapshot geometry;

        std::vector<RenderBatchSnapshot> renderBatches;

        std::vector<TextureSnapshot> textures;

        ExportSnapshot exports;

        bool operator==(
            const RegressionSnapshot&) const = default;
    };
}
