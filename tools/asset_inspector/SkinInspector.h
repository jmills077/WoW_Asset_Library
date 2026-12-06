#pragma once

#include <filesystem>
#include <optional>

namespace wow::tools
{
    int runSkinInspector(
        const std::filesystem::path& path,
        const std::optional<std::filesystem::path>&
        m2Path = std::nullopt);
}