#pragma once

#include <filesystem>

namespace wow::tools
{
    int runManifestInspector(
        const std::filesystem::path& manifestPath,
        const std::filesystem::path& exportRoot);
}