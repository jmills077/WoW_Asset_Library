#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/assets/ModelAsset.h"
#include "wow/resources/AssetResourceIndex.h"
#include "wow/exporters/ObjModelExportOptions.h"
#include "wow/exporters/ObjModelExportReport.h"

namespace wow::exporters
{
    /// Writes a textured OBJ/MTL package from an engine-neutral ModelAsset.
    ///
    /// This exporter knows nothing about source formats. Format-specific
    /// checks (for example, which M2 shaders OBJ can represent) live in
    /// adapters such as M2ObjModelExporter.
    class ObjModelExporter
    {
    public:

        [[nodiscard]]
        static core::Result<ObjModelExportReport>
            exportModel(
                const assets::ModelAsset& model,
                const resources::AssetResourceIndex& index,
                const std::filesystem::path& outputDirectory,
                const ObjModelExportOptions& options);

        [[nodiscard]]
        static core::Result<void> validateOptions(
            const ObjModelExportOptions& options);
    };
}
