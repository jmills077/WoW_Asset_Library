#pragma once

#include <cstdint>
#include <filesystem>

#include "wow/assembly/ResolvedM2Model.h"
#include "wow/resources/AssetResourceIndex.h"
#include "wow/resources/WowExportManifest.h"

namespace wow::loaders
{
    struct WowExportLoadedModel
    {
        assembly::ResolvedM2Model resolvedModel;

        resources::WowExportManifest manifest;
        resources::AssetResourceIndex resourceIndex;

        std::filesystem::path m2Path;
        std::filesystem::path skinPath;

        std::uint32_t skinFileDataId = 0;
    };
}