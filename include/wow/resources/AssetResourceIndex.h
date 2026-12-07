#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <unordered_map>

#include "wow/core/Result.h"

namespace wow::resources
{
    class AssetResourceIndex
    {
    public:
        [[nodiscard]]
        core::Result<void> registerFile(
            std::uint32_t fileDataId,
            const std::filesystem::path& path);

        [[nodiscard]]
        core::Result<std::filesystem::path> find(
            std::uint32_t fileDataId) const;

        [[nodiscard]]
        core::Result<std::filesystem::path> resolve(
            std::uint32_t fileDataId) const;

        [[nodiscard]]
        bool contains(
            std::uint32_t fileDataId) const noexcept;

        [[nodiscard]]
        std::size_t size() const noexcept;

        [[nodiscard]]
        bool empty() const noexcept;

        void clear() noexcept;

    private:
        std::unordered_map<
            std::uint32_t,
            std::filesystem::path> m_files;

        std::unordered_map<
            std::filesystem::path,
            std::uint32_t> m_fileIds;
    };
}