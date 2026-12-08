#include <gtest/gtest.h>

#include <cstdint>
#include <sstream>
#include <string>

#include "wow/assets/Image.h"
#include "wow/formats/png/PngWriter.h"

namespace
{
    using wow::assets::Image;
    using wow::formats::png::PngWriter;

    std::uint32_t readBigEndian(const std::string& bytes, std::size_t at)
    {
        return (std::uint32_t(std::uint8_t(bytes[at])) << 24) |
            (std::uint32_t(std::uint8_t(bytes[at + 1])) << 16) |
            (std::uint32_t(std::uint8_t(bytes[at + 2])) << 8) |
            std::uint32_t(std::uint8_t(bytes[at + 3]));
    }

    std::string encode(const Image& image)
    {
        std::ostringstream output(std::ios::binary);
        const auto result = PngWriter::write(image, output);
        EXPECT_TRUE(result);
        return output.str();
    }
}

TEST(PngWriterTests, WritesSignatureAndHeader)
{
    auto image = Image::create(3, 2);
    ASSERT_TRUE(image);

    const auto png = encode(image.value());

    ASSERT_GT(png.size(), 33u);
    EXPECT_EQ(png.substr(0, 8), std::string("\x89PNG\r\n\x1A\n", 8));

    // IHDR: length 13, type, width, height, depth 8, colour type 6.
    EXPECT_EQ(readBigEndian(png, 8), 13u);
    EXPECT_EQ(png.substr(12, 4), "IHDR");
    EXPECT_EQ(readBigEndian(png, 16), 3u);
    EXPECT_EQ(readBigEndian(png, 20), 2u);
    EXPECT_EQ(std::uint8_t(png[24]), 8u);
    EXPECT_EQ(std::uint8_t(png[25]), 6u);

    // Known CRC of this IHDR chunk.
    EXPECT_EQ(readBigEndian(png, 29), 0x9D74661Au);
}

TEST(PngWriterTests, EndsWithIendChunk)
{
    auto image = Image::create(1, 1);
    ASSERT_TRUE(image);

    const auto png = encode(image.value());

    // IEND with zero length and its fixed CRC.
    EXPECT_EQ(png.substr(png.size() - 12),
        std::string("\0\0\0\0IEND\xAE\x42\x60\x82", 12));
}

TEST(PngWriterTests, StoresRawPixelsWithFilterBytes)
{
    auto image = Image::create(2, 1);
    ASSERT_TRUE(image);

    image.value().pixels()[0] = { 10, 20, 30, 40 };
    image.value().pixels()[1] = { 50, 60, 70, 80 };

    const auto png = encode(image.value());

    // Signature (8) + IHDR chunk (25) + IDAT length/type (8)
    // + zlib header (2) + stored block header (5) = raw data offset.
    const std::size_t raw = 8 + 25 + 8 + 2 + 5;

    EXPECT_EQ(png.substr(41 - 4, 4), "IDAT");
    EXPECT_EQ(std::uint8_t(png[raw]), 0u);  // filter: None
    EXPECT_EQ(png.substr(raw + 1, 8),
        std::string("\x0A\x14\x1E\x28\x32\x3C\x46\x50", 8));
}

TEST(PngWriterTests, SplitsLargeImagesIntoMultipleStoredBlocks)
{
    // 256 x 128 RGBA = 131,200 raw bytes, more than one 65,535-byte block.
    auto image = Image::create(256, 128);
    ASSERT_TRUE(image);

    const auto png = encode(image.value());
    const auto idatLength = readBigEndian(png, 33);

    // zlib header + 3 block headers + raw data + Adler-32.
    EXPECT_EQ(idatLength, 2u + 3u * 5u + 128u * (256u * 4u + 1u) + 4u);
}
