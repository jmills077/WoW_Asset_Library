#pragma once

#include <filesystem>
#include <ostream>

#include "wow/core/Result.h"
#include "wow/exporters/ObjMaterialMapping.h"

namespace wow::exporters
{
    class MtlWriter
    {
    public:
        [[nodiscard]]
        static core::Result<void> write(
            std::ostream& output,
            const ObjMaterialMapping& mapping);

        [[nodiscard]]
        static core::Result<void> write(
            const std::filesystem::path& path,
            const ObjMaterialMapping& mapping);
    };
}