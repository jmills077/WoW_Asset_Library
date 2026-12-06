#pragma once

namespace wow::math
{
    struct Vector3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        constexpr bool operator==(
            const Vector3&) const noexcept = default;
    };
}