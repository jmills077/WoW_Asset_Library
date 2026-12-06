#pragma once

#include <span>

#include "wow/core/Result.h"
#include "wow/assets/StaticMesh.h"

#include "wow/formats/m2/M2Vertex.h"
#include "wow/formats/skin/SkinTopology.h"

namespace wow::assembly
{
    class M2MeshAssembler
    {
    public:
        [[nodiscard]]
        static core::Result<assets::StaticMesh> assemble(
            std::span<const formats::m2::M2Vertex>
            vertices,

            const formats::skin::SkinTopology&
            topology);
    };
}