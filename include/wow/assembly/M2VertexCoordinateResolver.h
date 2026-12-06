#pragma once

#include "wow/assembly/M2VertexCoordinateLayout.h"

namespace wow::assembly
{
    class M2VertexCoordinateResolver
    {
    public:
        [[nodiscard]]
        static M2VertexCoordinateLayout resolve(
            M2VertexShader shader) noexcept;
    };
}