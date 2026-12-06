#pragma once

#include "wow/assembly/M2PixelShaderTraits.h"

namespace wow::assembly
{
    class M2PixelShaderTraitsResolver
    {
    public:
        [[nodiscard]]
        static M2PixelShaderTraits resolve(
            M2PixelShader shader) noexcept;
    };
}