#pragma once

namespace wow::math
{
    struct Vector2
    {
        float x = 0.0f;
        float y = 0.0f;

        constexpr bool operator==(
            const Vector2&) const noexcept = default;
    };
}