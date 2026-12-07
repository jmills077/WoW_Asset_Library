#pragma once

#include "wow/core/Result.h"
#include "wow/assets/ModelAsset.h"
#include "wow/exporters/ObjMaterialMapping.h"

namespace wow::exporters
{
    class ObjMaterialMapper
    {
    public:
        [[nodiscard]]
        static core::Result<ObjMaterialMapping> map(const assets::ModelAsset& model);
    };
}