
#pragma once

#include "RegressionSnapshot.h"

#include <filesystem>
#include <string>
#include <string_view>

namespace wow::regression
{
    class SnapshotSerializer
    {
    public:
        [[nodiscard]] static std::string serialize(
            const RegressionSnapshot& snapshot);

        [[nodiscard]] static RegressionSnapshot deserialize(
            std::string_view jsonText);

        static void save(
            const RegressionSnapshot& snapshot,
            const std::filesystem::path& path);

        [[nodiscard]] static RegressionSnapshot load(
            const std::filesystem::path& path);
    };
}
