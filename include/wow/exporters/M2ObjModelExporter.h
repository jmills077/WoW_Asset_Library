#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/assembly/ResolvedM2Model.h"
#include "wow/resources/AssetResourceIndex.h"
#include "wow/exporters/ObjModelExportOptions.h"
#include "wow/exporters/ObjModelExportReport.h"

namespace wow::exporters
{
    /// M2 adapter for ObjModelExporter.
    ///
    /// OBJ/MTL can only show a single diffuse texture with opaque or
    /// alpha-tested blending. This adapter rejects M2 render batches that
    /// would be exported incorrectly, then exports the model's
    /// engine-neutral ModelAsset.
    class M2ObjModelExporter
    {
    public:

        [[nodiscard]]
        static core::Result<ObjModelExportReport>
            exportModel(
                const assembly::ResolvedM2Model& model,
                const resources::AssetResourceIndex& index,
                const std::filesystem::path& outputDirectory,
                const ObjModelExportOptions& options);

        /// Checks that every render batch uses a shader and blend mode
        /// OBJ/MTL can represent.
        [[nodiscard]]
        static core::Result<void> validateRepresentable(
            const assembly::ResolvedM2Model& model);
    };
}
