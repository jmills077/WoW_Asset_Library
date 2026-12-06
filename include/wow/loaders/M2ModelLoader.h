#pragma once

#include <cstddef>
#include <filesystem>
#include <span>

#include "wow/core/Result.h"
#include "wow/assembly/ResolvedM2Model.h"

namespace wow::loaders
{
    class M2ModelLoader
    {
    public:
        [[nodiscard]]
        static core::Result<assembly::ResolvedM2Model> load(
            std::span<const std::byte> m2Data,
            std::span<const std::byte> skinData);

        [[nodiscard]]
        static core::Result<assembly::ResolvedM2Model> load(
            const std::filesystem::path& m2Path,
            const std::filesystem::path& skinPath);
    };
}