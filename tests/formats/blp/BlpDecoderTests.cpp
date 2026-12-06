#include <gtest/gtest.h>

#include <wow/formats/blp/BlpParser.h>
#include <wow/formats/blp/BlpDecoder.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wow::formats::blp
{
    using assets::Rgba8;

    class BlpDecoderTests : public ::testing::Test
    {
    protected:

        std::vector<std::byte> m_data;

        void writeUint8(
            std::size_t offset,
            std::uint8_t value
        )
        {
            m_data.at(offset) =
                static_cast<std::byte>(value);
        }

        void writeUint32(
            std::size_t offset,
            std::uint32_t value
        )
        {
            for (std::size_t i = 0; i < 4; ++i)
            {
                writeUint8(
                    offset + i,
                    static_cast<std::uint8_t>(
                        (value >> (i * 8)) & 0xFFu
                        )
                );
            }
        }

        void createBlp(
            std::uint8_t encoding,
            std::uint8_t alphaDepth,
            std::uint8_t alphaEncoding,
            std::uint32_t payloadSize
        )
        {
            m_data.assign(
                Blp2DataOffset + payloadSize,
                std::byte{ 0 }
            );

            writeUint32(0, Blp2Magic);
            writeUint32(4, 1);

            writeUint8(8, encoding);
            writeUint8(9, alphaDepth);
            writeUint8(10, alphaEncoding);
            writeUint8(11, 0);

            writeUint32(12, 4);
            writeUint32(16, 4);

            writeUint32(
                20,
                static_cast<std::uint32_t>(
                    Blp2DataOffset
                    )
            );

            writeUint32(84, payloadSize);
        }

        void writeRedEndpoint(
            std::size_t offset
        )
        {
            writeUint8(offset, 0x00);
            writeUint8(offset + 1, 0xF8);
        }
    };

    TEST_F(BlpDecoderTests, DecodesOpaqueBc1Texture)
    {
        createBlp(2, 0, 0, 8);

        writeRedEndpoint(Blp2DataOffset);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        EXPECT_EQ(image.value().width(), 4u);
        EXPECT_EQ(image.value().height(), 4u);

        const Rgba8 expected{ 255, 0, 0, 255 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, DecodesBc1OneBitAlpha)
    {
        createBlp(2, 1, 0, 8);

        // Both color endpoints are zero.
        // Every pixel selects palette index 3.
        writeUint32(
            Blp2DataOffset + 4,
            0xFFFFFFFFu
        );

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 0, 0, 0, 0 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, SelectsOpaqueBc1AlphaMode)
    {
        createBlp(2, 0, 0, 8);

        writeUint32(
            Blp2DataOffset + 4,
            0xFFFFFFFFu
        );

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 0, 0, 0, 255 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, DecodesBc2Texture)
    {
        createBlp(2, 4, 1, 16);

        for (std::size_t i = 0; i < 8; ++i)
        {
            writeUint8(
                Blp2DataOffset + i,
                0x88
            );
        }

        writeRedEndpoint(Blp2DataOffset + 8);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 255, 0, 0, 136 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, DecodesBc3Texture)
    {
        createBlp(2, 8, 7, 16);

        writeUint8(Blp2DataOffset, 128);

        writeRedEndpoint(Blp2DataOffset + 8);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 255, 0, 0, 128 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, DecodesSelectedMipmap)
    {
        createBlp(2, 0, 0, 8);

        m_data.resize(
            Blp2DataOffset + 24,
            std::byte{ 0 }
        );

        writeUint8(11, 1);

        writeUint32(
            24,
            static_cast<std::uint32_t>(
                Blp2DataOffset + 8
                )
        );

        writeUint32(
            28,
            static_cast<std::uint32_t>(
                Blp2DataOffset + 16
                )
        );

        writeUint32(88, 8);
        writeUint32(92, 8);

        // Mipmap 0: red, 4 x 4.
        writeRedEndpoint(Blp2DataOffset);

        // Mipmap 1: green, 2 x 2.
        writeUint8(Blp2DataOffset + 8, 0xE0);
        writeUint8(Blp2DataOffset + 9, 0x07);

        // Mipmap 2: blue, 1 x 1.
        writeUint8(Blp2DataOffset + 16, 0x1F);
        writeUint8(Blp2DataOffset + 17, 0x00);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value(),
            1
        );

        ASSERT_TRUE(image);

        EXPECT_EQ(image.value().width(), 2u);
        EXPECT_EQ(image.value().height(), 2u);
        EXPECT_EQ(image.value().pixelCount(), 4u);

        const Rgba8 green{ 0, 255, 0, 255 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, green);
        }

        auto smallest = BlpDecoder::decodeMipmap(
            texture.value(),
            2
        );

        ASSERT_TRUE(smallest);

        EXPECT_EQ(smallest.value().width(), 1u);
        EXPECT_EQ(smallest.value().height(), 1u);
        EXPECT_EQ(smallest.value().pixelCount(), 1u);

        const Rgba8 blue{ 0, 0, 255, 255 };

        EXPECT_EQ(smallest.value().pixels()[0], blue);
    }

    TEST_F(BlpDecoderTests, RejectsInvalidMipmapLevel)
    {
        createBlp(2, 0, 0, 8);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value(),
            1
        );

        ASSERT_FALSE(image);

        EXPECT_EQ(
            image.error().code,
            core::ErrorCode::OutOfBounds
        );
    }

    TEST_F(BlpDecoderTests, RejectsUnsupportedBgraDecoding)
    {
        createBlp(3, 8, 0, 64);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_FALSE(image);

        EXPECT_EQ(
            image.error().code,
            core::ErrorCode::UnsupportedFormat
        );
    }

    TEST_F(BlpDecoderTests, RejectsUnsupportedIndexedDecoding)
    {
        createBlp(1, 0, 0, 16);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_FALSE(image);

        EXPECT_EQ(
            image.error().code,
            core::ErrorCode::UnsupportedFormat
        );
    }
}