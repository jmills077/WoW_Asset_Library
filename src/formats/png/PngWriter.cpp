#include "wow/formats/png/PngWriter.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include "wow/core/ErrorCode.h"

namespace wow::formats::png
{
    namespace
    {
        constexpr std::array<std::uint8_t, 8> Signature{
            0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };

        // Largest payload of one stored deflate block.
        constexpr std::size_t MaxStoredBlock = 65535;

        const std::array<std::uint32_t, 256>& crcTable()
        {
            static const auto table = []
            {
                std::array<std::uint32_t, 256> values{};

                for (std::uint32_t n = 0; n < 256; ++n)
                {
                    std::uint32_t c = n;

                    for (int k = 0; k < 8; ++k)
                    {
                        c = (c & 1u)
                            ? 0xEDB88320u ^ (c >> 1)
                            : c >> 1;
                    }

                    values[n] = c;
                }

                return values;
            }();

            return table;
        }

        std::uint32_t crc32(
            const std::vector<std::uint8_t>& bytes,
            std::size_t first)
        {
            std::uint32_t c = 0xFFFFFFFFu;

            for (std::size_t i = first; i < bytes.size(); ++i)
            {
                c = crcTable()[(c ^ bytes[i]) & 0xFFu] ^ (c >> 8);
            }

            return c ^ 0xFFFFFFFFu;
        }

        void appendUint32BigEndian(
            std::vector<std::uint8_t>& out,
            std::uint32_t value)
        {
            out.push_back(static_cast<std::uint8_t>(value >> 24));
            out.push_back(static_cast<std::uint8_t>(value >> 16));
            out.push_back(static_cast<std::uint8_t>(value >> 8));
            out.push_back(static_cast<std::uint8_t>(value));
        }

        void appendChunk(
            std::vector<std::uint8_t>& out,
            const char (&type)[5],
            const std::vector<std::uint8_t>& data)
        {
            appendUint32BigEndian(
                out, static_cast<std::uint32_t>(data.size()));

            const auto crcStart = out.size();

            out.insert(out.end(), type, type + 4);
            out.insert(out.end(), data.begin(), data.end());

            appendUint32BigEndian(out, crc32(out, crcStart));
        }

        // zlib stream containing stored (uncompressed) deflate blocks.
        std::vector<std::uint8_t> zlibStore(
            const std::vector<std::uint8_t>& raw)
        {
            std::vector<std::uint8_t> out;

            out.reserve(
                raw.size() + raw.size() / MaxStoredBlock * 5 + 16);

            // CMF/FLG: deflate, 32K window, no dictionary, check bits.
            out.push_back(0x78);
            out.push_back(0x01);

            std::size_t offset = 0;

            do
            {
                const auto length =
                    std::min(MaxStoredBlock, raw.size() - offset);

                const bool last = offset + length == raw.size();

                out.push_back(last ? 1 : 0);

                const auto len = static_cast<std::uint16_t>(length);
                const auto nlen = static_cast<std::uint16_t>(~len);

                out.push_back(static_cast<std::uint8_t>(len));
                out.push_back(static_cast<std::uint8_t>(len >> 8));
                out.push_back(static_cast<std::uint8_t>(nlen));
                out.push_back(static_cast<std::uint8_t>(nlen >> 8));

                const auto begin =
                    raw.begin() + static_cast<std::ptrdiff_t>(offset);

                out.insert(
                    out.end(),
                    begin,
                    begin + static_cast<std::ptrdiff_t>(length));

                offset += length;
            } while (offset < raw.size());

            // Adler-32 of the uncompressed data.
            std::uint32_t a = 1;
            std::uint32_t b = 0;

            for (const auto byte : raw)
            {
                a = (a + byte) % 65521u;
                b = (b + a) % 65521u;
            }

            appendUint32BigEndian(out, (b << 16) | a);

            return out;
        }

        std::vector<std::uint8_t> encode(const assets::Image& image)
        {
            const auto width = image.width();
            const auto height = image.height();
            const auto pixels = image.pixels();

            std::vector<std::uint8_t> header;

            appendUint32BigEndian(header, width);
            appendUint32BigEndian(header, height);
            header.push_back(8);  // bit depth
            header.push_back(6);  // colour type: RGBA
            header.push_back(0);  // compression: deflate
            header.push_back(0);  // filter method
            header.push_back(0);  // no interlace

            // Each scanline is prefixed with filter type 0 (None).
            std::vector<std::uint8_t> raw;

            raw.reserve(
                static_cast<std::size_t>(height) *
                (static_cast<std::size_t>(width) * 4 + 1));

            for (std::uint32_t y = 0; y < height; ++y)
            {
                raw.push_back(0);

                for (std::uint32_t x = 0; x < width; ++x)
                {
                    const auto& p =
                        pixels[static_cast<std::size_t>(y) * width + x];

                    raw.push_back(p.r);
                    raw.push_back(p.g);
                    raw.push_back(p.b);
                    raw.push_back(p.a);
                }
            }

            std::vector<std::uint8_t> out(
                Signature.begin(), Signature.end());

            appendChunk(out, "IHDR", header);
            appendChunk(out, "IDAT", zlibStore(raw));
            appendChunk(out, "IEND", {});

            return out;
        }
    }

    core::Result<void> PngWriter::write(
        const assets::Image& image,
        std::ostream& output)
    {
        if (image.width() == 0 || image.height() == 0)
        {
            return core::Result<void>::failure({
                core::ErrorCode::InvalidArgument,
                "Cannot write an empty image as PNG.",
                std::nullopt
                });
        }

        const auto bytes = encode(image);

        output.write(
            reinterpret_cast<const char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()));

        if (!output)
        {
            return core::Result<void>::failure({
                core::ErrorCode::FileWriteFailed,
                "Failed to write PNG data.",
                std::nullopt
                });
        }

        return core::Result<void>::success();
    }

    core::Result<void> PngWriter::write(
        const assets::Image& image,
        const std::filesystem::path& path)
    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);

        if (!output)
        {
            return core::Result<void>::failure({
                core::ErrorCode::FileOpenFailed,
                "Failed to open PNG output file: " + path.string(),
                std::nullopt
                });
        }

        return write(image, output);
    }
}
