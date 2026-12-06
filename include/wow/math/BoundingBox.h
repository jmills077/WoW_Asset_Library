#pragma once

#include "wow/math/Vector3.h"

namespace wow::math
{
    struct BoundingBox
    {
        Vector3 min;
        Vector3 max;

        constexpr bool operator==(
            const BoundingBox&) const noexcept = default;
    };
}