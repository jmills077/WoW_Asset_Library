#include <gtest/gtest.h>

#include <wow/assets/Image.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>

namespace wow::assets
{
    TEST(ImageTests, CreatesValidImage)
    {
        auto result = Image::create(8, 4);

        ASSERT_TRUE(result);

        const auto& image = result.value();

        EXPECT_EQ(image.width(), 8u);
        EXPECT_EQ(image.height(), 4u);
        EXPECT_EQ(image.pixelCount(), 32u);
        EXPECT_EQ(image.dataSize(), 128u);
        EXPECT_EQ(image.format(), TextureFormat::RGBA8);
    }

    TEST(ImageTests, InitializesPixels)
    {
        auto result = Image::create(4, 4);

        ASSERT_TRUE(result);

        const Rgba8 expected{ 0, 0, 0, 255 };

        for (const auto& pixel : result.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST(ImageTests, SupportsMutablePixelAccess)
    {
        auto result = Image::create(2, 2);

        ASSERT_TRUE(result);

        auto& image = result.value();

        const Rgba8 red{ 255, 0, 0, 255 };

        image.pixels()[0] = red;

        EXPECT_EQ(image.pixels()[0], red);
    }

    TEST(ImageTests, SupportsConstPixelAccess)
    {
        auto result = Image::create(2, 2);

        ASSERT_TRUE(result);

        const auto& image = result.value();

        EXPECT_EQ(image.pixels().size(), 4u);
    }

    TEST(ImageTests, StoresPixelsContiguously)
    {
        auto result = Image::create(2, 2);

        ASSERT_TRUE(result);

        const auto pixels = result.value().pixels();

        EXPECT_EQ(
            &pixels[1],
            pixels.data() + 1
        );

        EXPECT_EQ(
            result.value().data().size(),
            16u
        );
    }

    TEST(ImageTests, ExposesRgbaByteOrdering)
    {
        auto result = Image::create(1, 1);

        ASSERT_TRUE(result);

        auto& image = result.value();

        image.pixels()[0] =
            Rgba8{ 0x11, 0x22, 0x33, 0x44 };

        const auto bytes = image.data();

        ASSERT_EQ(bytes.size(), 4u);

        EXPECT_EQ(bytes[0], std::byte{ 0x11 });
        EXPECT_EQ(bytes[1], std::byte{ 0x22 });
        EXPECT_EQ(bytes[2], std::byte{ 0x33 });
        EXPECT_EQ(bytes[3], std::byte{ 0x44 });
    }

    TEST(ImageTests, ByteViewDoesNotCopy)
    {
        auto result = Image::create(2, 2);

        ASSERT_TRUE(result);

        auto& image = result.value();

        const auto bytes = image.data();

        EXPECT_EQ(
            bytes.data(),
            reinterpret_cast<const std::byte*>(
                image.pixels().data()
                )
        );

        image.pixels()[0].r = 0xAB;

        EXPECT_EQ(bytes[0], std::byte{ 0xAB });
    }

    TEST(ImageTests, SupportsIndependentCopies)
    {
        auto result = Image::create(2, 2);

        ASSERT_TRUE(result);

        auto& original = result.value();

        const Rgba8 red{ 255, 0, 0, 255 };
        const Rgba8 blue{ 0, 0, 255, 255 };

        original.pixels()[0] = red;

        auto copy = original;

        copy.pixels()[0] = blue;

        EXPECT_EQ(original.pixels()[0], red);
        EXPECT_EQ(copy.pixels()[0], blue);

        EXPECT_NE(
            original.pixels().data(),
            copy.pixels().data()
        );
    }

    TEST(ImageTests, SupportsMoveConstruction)
    {
        auto result = Image::create(2, 2);

        ASSERT_TRUE(result);

        auto original = std::move(result).value();

        const auto* address =
            original.pixels().data();

        auto moved = std::move(original);

        EXPECT_EQ(moved.width(), 2u);
        EXPECT_EQ(moved.height(), 2u);
        EXPECT_EQ(moved.pixelCount(), 4u);

        EXPECT_EQ(
            moved.pixels().data(),
            address
        );
    }

    TEST(ImageTests, RejectsZeroWidth)
    {
        auto result = Image::create(0, 4);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    TEST(ImageTests, RejectsZeroHeight)
    {
        auto result = Image::create(4, 0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    TEST(ImageTests, RejectsUnrepresentableDimensions)
    {
        constexpr auto maxDimension =
            std::numeric_limits<std::uint32_t>::max();

        auto result = Image::create(
            maxDimension,
            maxDimension
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }
}