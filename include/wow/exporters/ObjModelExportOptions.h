#pragma once

#include <string>

#include "wow/exporters/ObjWriter.h"

namespace wow::exporters
{
    struct ObjModelExportOptions
    {
        std::string filenameStem;

        ObjWriteOptions geometryOptions{};
    };
}