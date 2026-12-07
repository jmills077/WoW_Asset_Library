#pragma once

#include <filesystem>
#include <string_view>

#include "wow/core/Result.h"
#include "wow/resources/AssetResourceIndex.h"
#include "wow/resources/WowExportManifest.h"

namespace wow::resources
{
    class WowExportManifestLoader
    {
    public:
        [[nodiscard]]
        static core::Result<WowExportManifest> parse(
            std::string_view json,
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot);

        [[nodiscard]]
        static core::Result<WowExportManifest> load(
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot);

        [[nodiscard]]
        static core::Result<void> registerResources(
            const WowExportManifest& manifest,
            AssetResourceIndex& index);
    };
}