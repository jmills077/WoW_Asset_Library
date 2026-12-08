#pragma once

#include <filesystem>

namespace wow::tools
{
    int runModelGltfExporter(
        const std::filesystem::path& m2Path,
        const std::filesystem::path& manifestPath,
        const std::filesystem::path& exportRoot,
        const std::filesystem::path& outputDirectory);
}
