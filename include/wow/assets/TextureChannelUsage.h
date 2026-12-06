#pragma once

namespace wow::assets
{
    struct TextureChannelUsage
    {
        bool rgb = false;
        bool alpha = false;

        [[nodiscard]]
        constexpr bool empty() const noexcept
        {
            return !rgb && !alpha;
        }

        [[nodiscard]]
        constexpr bool isUsed() const noexcept
        {
            return rgb || alpha;
        }

        [[nodiscard]]
        constexpr TextureChannelUsage combinedWith(
            const TextureChannelUsage& other) const noexcept
        {
            return
            {
                rgb || other.rgb,
                alpha || other.alpha
            };
        }

        constexpr bool operator==(
            const TextureChannelUsage&) const noexcept =
            default;
    };
}