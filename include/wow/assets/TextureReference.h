#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace wow::assets
{
    struct TextureReference
    {
        std::optional<std::uint32_t> fileDataId;
        std::string filename;

        [[nodiscard]]
        bool hasFileDataId() const noexcept
        {
            return fileDataId.has_value() &&
                fileDataId.value() != 0;
        }

        [[nodiscard]]
        bool hasFilename() const noexcept
        {
            return !filename.empty();
        }

        [[nodiscard]]
        bool hasIdentity() const noexcept
        {
            return hasFileDataId() || hasFilename();
        }

        bool operator==(
            const TextureReference&) const = default;
    };
}