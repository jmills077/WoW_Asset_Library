#pragma once

#include <filesystem>

namespace wow::tools
{
    int runM2ObjExporter(
        const std::filesystem::path& m2Path,
        const std::filesystem::path& skinPath,
        const std::filesystem::path& outputPath);
}