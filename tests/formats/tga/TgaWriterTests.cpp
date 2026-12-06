#include <gtest/gtest.h>

#include <wow/formats/tga/TgaWriter.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace wow::formats::tga
{
    using assets::Image;
    using assets::Rgba8;

    class TgaWriterTests : public ::testing::Test
    {
    protected:

        static std::uint8_t byteAt(
            const std::vector<std::byte>& data,
            std::size_t offset
        )
        {
            return std::to_integer<std::uint8_t>(
                data.at(offset)
            );
        }
    };

    TEST_F(TgaWriterTests, EncodesExpectedFileSize)
    {
        auto image = Image::create(4, 3);

        ASSERT_TRUE(image);

        auto result = TgaWriter::encode(image.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 66u);
    }

    TEST_F(TgaWriterTests, EncodesCorrectHeader)
    {
        auto image = Image::create(2, 3);

        ASSERT_TRUE(image);

        auto result = TgaWriter::encode(image.value());

        ASSERT_TRUE(result);

        const std::array<std::uint8_t, 18> expected{
            0, 0, 2,
            0, 0, 0, 0, 0,
            0, 0,
            0, 0,
            2, 0,
            3, 0,
            32,
            0x28
        };

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                byteAt(result.value(), i),
                expected[i]
            );
        }
    }

    TEST_F(TgaWriterTests, EncodesLittleEndianDimensions)
    {
        auto image = Image::create(300, 500);

        ASSERT_TRUE(image);

        auto result = TgaWriter::encode(image.value());

        ASSERT_TRUE(result);

        const auto& data = result.value();

        // 300 = 0x012C
        EXPECT_EQ(byteAt(data, 12), 0x2Cu);
        EXPECT_EQ(byteAt(data, 13), 0x01u);

        // 500 = 0x01F4
        EXPECT_EQ(byteAt(data, 14), 0xF4u);
        EXPECT_EQ(byteAt(data, 15), 0x01u);
    }

    TEST_F(TgaWriterTests, ConvertsRgbaToBgra)
    {
        auto image = Image::create(1, 1);

        ASSERT_TRUE(image);

        image.value().pixels()[0] =
            Rgba8{ 10, 20, 30, 40 };

        auto result = TgaWriter::encode(image.value());

        ASSERT_TRUE(result);

        const auto& data = result.value();

        EXPECT_EQ(byteAt(data, 18), 30u);
        EXPECT_EQ(byteAt(data, 19), 20u);
        EXPECT_EQ(byteAt(data, 20), 10u);
        EXPECT_EQ(byteAt(data, 21), 40u);
    }

    TEST_F(TgaWriterTests, PreservesTransparentPixelColor)
    {
        auto image = Image::create(1, 1);

        ASSERT_TRUE(image);

        image.value().pixels()[0] =
            Rgba8{ 255, 128, 64, 0 };

        auto result = TgaWriter::encode(image.value());

        ASSERT_TRUE(result);

        const auto& data = result.value();

        EXPECT_EQ(byteAt(data, 18), 64u);
        EXPECT_EQ(byteAt(data, 19), 128u);
        EXPECT_EQ(byteAt(data, 20), 255u);
        EXPECT_EQ(byteAt(data, 21), 0u);
    }

    TEST_F(TgaWriterTests, PreservesRowMajorPixelOrder)
    {
        auto image = Image::create(2, 2);

        ASSERT_TRUE(image);

        auto pixels = image.value().pixels();

        pixels[0] = Rgba8{ 255, 0, 0, 255 };
        pixels[1] = Rgba8{ 0, 255, 0, 255 };
        pixels[2] = Rgba8{ 0, 0, 255, 255 };
        pixels[3] = Rgba8{ 255, 255, 255, 128 };

        auto result = TgaWriter::encode(image.value());

        ASSERT_TRUE(result);

        const std::array<std::uint8_t, 16> expected{
            0,   0,   255, 255,
            0,   255, 0,   255,
            255, 0,   0,   255,
            255, 255, 255, 128
        };

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                byteAt(result.value(), 18 + i),
                expected[i]
            );
        }
    }

    TEST_F(TgaWriterTests, DoesNotModifySourceImage)
    {
        auto image = Image::create(1, 1);

        ASSERT_TRUE(image);

        const Rgba8 original{ 10, 20, 30, 40 };

        image.value().pixels()[0] = original;

        auto result = TgaWriter::encode(image.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            image.value().pixels()[0],
            original
        );
    }

    TEST_F(TgaWriterTests, RejectsExcessiveWidth)
    {
        auto image = Image::create(65536, 1);

        ASSERT_TRUE(image);

        auto result = TgaWriter::encode(image.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    TEST_F(TgaWriterTests, RejectsExcessiveHeight)
    {
        auto image = Image::create(1, 65536);

        ASSERT_TRUE(image);

        auto result = TgaWriter::encode(image.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }
}