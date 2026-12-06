#pragma once

#include <filesystem>

namespace wow::tools
{
    int runModelInspector(
        const std::filesystem::path& m2Path,
        const std::filesystem::path& skinPath);
}