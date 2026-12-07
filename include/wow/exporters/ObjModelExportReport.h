#pragma once

#include <cstddef>
#include <filesystem>

#include "wow/exporters/ObjTextureExportReport.h"

namespace wow::exporters
{
    struct ObjModelExportReport
    {
        std::filesystem::path objPath;
        std::filesystem::path mtlPath;

        std::size_t vertexCount = 0;
        std::size_t indexCount = 0;
        std::size_t triangleCount = 0;

        std::size_t sectionCount = 0;
        std::size_t materialCount = 0;

        ObjTextureExportReport textureReport;

        [[nodiscard]]
        std::size_t textureCount() const noexcept
        {
            return textureReport.textureCount();
        }

        bool operator==(
            const ObjModelExportReport&) const = default;
    };
}