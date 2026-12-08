#include <gtest/gtest.h>

#include "wow/loaders/TextureLoader.h"

#include "../fixtures/FilesystemFixture.h"
#include "../fixtures/M2ModelFixture.h"

namespace
{
    using namespace wow::tests::fixtures;
    using wow::loaders::TextureLoader;

    Bytes makeOnePixelBlp()
    {
        Bytes data(1176);

        writeMagic(data, 0, "BLP2");
        writeUInt32(data, 4, 1);
        data[8] = std::byte{ 3 };
        data[9] = std::byte{ 8 };
        data[10] = std::byte{ 8 };
        writeUInt32(data, 12, 1);
        writeUInt32(data, 16, 1);
        writeUInt32(data, 20, 1172);
        writeUInt32(data, 84, 4);

        // BGRA
        data[1172] = std::byte{ 30 };
        data[1173] = std::byte{ 20 };
        data[1174] = std::byte{ 10 };
        data[1175] = std::byte{ 128 };

        return data;
    }
}

TEST(TextureLoaderTests, DecodesTopMipmapToRgba)
{
    const auto data = makeOnePixelBlp();
    const auto result = TextureLoader::loadBlp(data);

    ASSERT_TRUE(result);
    EXPECT_EQ(result.value().image.width(), 1u);
    EXPECT_EQ(result.value().sourceSize, data.size());

    const auto pixel = result.value().image.pixels()[0];
    EXPECT_EQ(pixel.r, 10);
    EXPECT_EQ(pixel.g, 20);
    EXPECT_EQ(pixel.b, 30);
    EXPECT_EQ(pixel.a, 128);
}

TEST(TextureLoaderTests, PrefixesParseErrorsWithStage)
{
    Bytes data(16);
    const auto result = TextureLoader::loadBlp(data);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().message.rfind("BLP parsing: ", 0), 0u);
}

TEST(TextureLoaderTests, PrefixesMissingFileErrorsWithStage)
{
    TemporaryDirectory directory;
    const auto result =
        TextureLoader::loadBlp(directory.path() / "missing.blp");

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().message.rfind("file loading: ", 0), 0u);
}

TEST(TextureLoaderTests, LoadsFromFile)
{
    TemporaryDirectory directory;
    const auto path = directory.path() / "one.blp";

    ASSERT_TRUE(writeFile(path, makeOnePixelBlp()));

    const auto result = TextureLoader::loadBlp(path);

    ASSERT_TRUE(result);
    EXPECT_EQ(result.value().image.height(), 1u);
}
