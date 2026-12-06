#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <ostream>

#include "wow/core/Result.h"
#include "wow/assets/StaticMesh.h"

namespace wow::exporters
{
    enum class ObjCoordinateSystem : std::uint8_t
    {
        Native,
        YUp
    };

    struct ObjWriteOptions
    {
        ObjCoordinateSystem coordinateSystem =
            ObjCoordinateSystem::YUp;

        std::size_t uvChannel = 0;

        bool flipV = true;
    };

    class ObjWriter
    {
    public:
        [[nodiscard]]
        static core::Result<void> write(
            std::ostream& output,
            const assets::StaticMesh& mesh,
            const ObjWriteOptions& options = {});

        [[nodiscard]]
        static core::Result<void> write(
            const std::filesystem::path& path,
            const assets::StaticMesh& mesh,
            const ObjWriteOptions& options = {});
    };
}