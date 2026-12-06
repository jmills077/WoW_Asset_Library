#pragma once

#include <filesystem>

namespace wow::tools
{
    int runBlpInventory(
        const std::filesystem::path& root
    );
}