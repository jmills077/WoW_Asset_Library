#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/assembly/ResolvedM2Model.h"
#include "wow/resources/AssetResourceIndex.h"
#include "wow/exporters/ObjModelExportOptions.h"
#include "wow/exporters/ObjModelExportReport.h"

namespace wow::exporters
{
    class ObjModelExporter
    {
    public:

        [[nodiscard]]
        static core::Result<ObjModelExportReport>
            exportModel(
                const assembly::ResolvedM2Model& model,
                const resources::AssetResourceIndex& index,
                const std::filesystem::path& outputDirectory,
                const ObjModelExportOptions& options);
    };
}