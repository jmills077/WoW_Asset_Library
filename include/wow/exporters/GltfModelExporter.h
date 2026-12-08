#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "wow/core/Result.h"
#include "wow/assets/ModelAsset.h"
#include "wow/resources/AssetResourceIndex.h"

namespace wow::exporters
{
    enum class GltfCoordinateSystem : std::uint8_t
    {
        // Positions as stored in the source (WoW is Z-up).
        Native,

        // glTF convention: Y-up, right-handed. (x, y, z) -> (x, z, -y),
        // the same conversion ObjCoordinateSystem::YUp uses.
        YUp
    };

    struct GltfModelExportOptions
    {
        // Base name of the .gltf and .bin files. Letters, digits,
        // '_' and '-' only.
        std::string filenameStem;

        GltfCoordinateSystem coordinateSystem =
            GltfCoordinateSystem::YUp;
    };

    struct GltfModelExportReport
    {
        std::filesystem::path gltfPath;
        std::filesystem::path binPath;

        std::size_t vertexCount = 0;
        std::size_t indexCount = 0;
        std::size_t triangleCount = 0;
        std::size_t primitiveCount = 0;
        std::size_t materialCount = 0;

        std::vector<std::filesystem::path> texturePaths;
    };

    /// Writes a ModelAsset as a glTF 2.0 package: <stem>.gltf, <stem>.bin
    /// and textures/<FileDataID>.png.
    ///
    /// Unlike OBJ, glTF can represent WoW blend modes, so this exporter
    /// does not reject them:
    ///   Opaque -> OPAQUE, Masked -> MASK (cutoff 224/255),
    ///   every framebuffer blend mode -> BLEND (additive is approximated).
    /// Two-sided materials set doubleSided; unlit materials use
    /// KHR_materials_unlit. Each mesh section becomes one primitive using
    /// the material of the first render batch drawn on it.
    ///
    /// Bone indices and weights are not written yet: glTF requires a skin
    /// (skeleton) alongside JOINTS_0/WEIGHTS_0, and bones are not parsed.
    class GltfModelExporter
    {
    public:

        [[nodiscard]]
        static core::Result<GltfModelExportReport> exportModel(
            const assets::ModelAsset& model,
            const resources::AssetResourceIndex& index,
            const std::filesystem::path& outputDirectory,
            const GltfModelExportOptions& options);
    };
}
