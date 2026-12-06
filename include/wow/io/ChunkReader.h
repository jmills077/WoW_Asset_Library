#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"
#include "wow/io/FourCC.h"

namespace wow::io
{
    inline constexpr std::size_t ChunkHeaderSize = 8;

    struct ChunkView
    {
        FourCC id;

        std::uint32_t size = 0;

        std::size_t headerOffset = 0;
        std::size_t payloadOffset = 0;

        std::span<const std::byte> payload;

        [[nodiscard]]
        BinaryReader reader() const noexcept
        {
            return BinaryReader{ payload };
        }
    };

    class ChunkReader
    {
    public:
        explicit ChunkReader(
            std::span<const std::byte> data) noexcept;

        [[nodiscard]]
        core::Result<ChunkView> readNext();

        [[nodiscard]]
        core::Result<ChunkView> peekNext() const;

        [[nodiscard]]
        std::size_t position() const noexcept;

        [[nodiscard]]
        std::size_t size() const noexcept;

        [[nodiscard]]
        std::size_t remaining() const noexcept;

        [[nodiscard]]
        bool eof() const noexcept;

        void reset() noexcept;

    private:
        std::span<const std::byte> m_data;
        std::size_t m_position = 0;
    };
}