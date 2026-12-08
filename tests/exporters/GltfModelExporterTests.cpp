#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include <nlohmann/json.hpp>

#include "wow/core/ErrorCode.h"
#include "wow/loaders/M2ModelLoader.h"
#include "wow/exporters/GltfModelExporter.h"

#include "../fixtures/M2ModelFixture.h"
#include "../fixtures/FilesystemFixture.h"

namespace wow::exporters
{
    namespace
    {
        using namespace wow::tests::fixtures;
        using Json = nlohmann::json;

        Bytes makeBlp()
        {
            constexpr std::size_t dataOffset = 1172;

            Bytes data(dataOffset + 4);

            writeMagic(data, 0, "BLP2");

            // Direct content type.

            writeUInt32(data, 4, 1);

            // BGRA8 with 8-bit alpha.

            data[8] = std::byte{ 3 };
            data[9] = std::byte{ 8 };
            data[10] = std::byte{ 8 };

            // 1 x 1 image.

            writeUInt32(data, 12, 1);
            writeUInt32(data, 16, 1);

            // Base mipmap.

            writeUInt32(data, 20, dataOffset);
            writeUInt32(data, 84, 4);

            // BGRA pixel.

            data[1172] = std::byte{ 30 };
            data[1173] = std::byte{ 20 };
            data[1174] = std::byte{ 10 };
            data[1175] = std::byte{ 128 };

            return data;
        }

        std::string readFile(const std::filesystem::path& path)
        {
            std::ifstream input(path, std::ios::binary);

            return std::string(
                std::istreambuf_iterator<char>(input),
                std::istreambuf_iterator<char>());
        }
    }

    class GltfModelExporterTests : public ::testing::Test
    {
    protected:

        TemporaryDirectory directory;
        std::filesystem::path outputPath;
        resources::AssetResourceIndex index;
        GltfModelExportOptions options;

        void SetUp() override
        {
            const auto sourcePath = directory.path() / "sample.blp";
            outputPath = directory.path() / "output";

            ASSERT_TRUE(writeFile(sourcePath, makeBlp()));
            ASSERT_TRUE(index.registerFile(100, sourcePath));

            options.filenameStem = "sample";
        }

        assets::ModelAsset loadModel()
        {
            auto model = loaders::M2ModelLoader::load(
                makeChunkedM2(), makeSkin());

            EXPECT_TRUE(model);

            return std::move(model).value().model;
        }

        Json exportAndRead(const assets::ModelAsset& model)
        {
            const auto result = GltfModelExporter::exportModel(
                model, index, outputPath, options);

            EXPECT_TRUE(result) <<
                (result ? "" : result.error().message);

            return Json::parse(readFile(outputPath / "sample.gltf"));
        }
    };

    TEST_F(GltfModelExporterTests, WritesGltfBinAndPngTexture)
    {
        const auto model = loadModel();

        const auto result = GltfModelExporter::exportModel(
            model, index, outputPath, options);

        ASSERT_TRUE(result);

        EXPECT_TRUE(std::filesystem::is_regular_file(
            outputPath / "sample.gltf"));
        EXPECT_TRUE(std::filesystem::is_regular_file(
            outputPath / "sample.bin"));
        EXPECT_TRUE(std::filesystem::is_regular_file(
            outputPath / "textures/100.png"));

        EXPECT_EQ(result.value().vertexCount, model.vertexCount());
        EXPECT_EQ(result.value().indexCount, model.indexCount());
        EXPECT_EQ(result.value().texturePaths.size(), 1u);
    }

    TEST_F(GltfModelExporterTests, DocumentIsGltf2WithOneMeshNode)
    {
        const auto gltf = exportAndRead(loadModel());

        EXPECT_EQ(gltf["asset"]["version"], "2.0");
        EXPECT_EQ(gltf["scenes"][0]["nodes"], Json::array({ 0 }));
        EXPECT_EQ(gltf["nodes"][0]["mesh"], 0);
        EXPECT_FALSE(gltf["meshes"][0]["primitives"].empty());
    }

    TEST_F(GltfModelExporterTests, BufferLengthMatchesBinFile)
    {
        const auto gltf = exportAndRead(loadModel());

        const auto binSize =
            std::filesystem::file_size(outputPath / "sample.bin");

        EXPECT_EQ(gltf["buffers"][0]["byteLength"], binSize);
        EXPECT_EQ(gltf["buffers"][0]["uri"], "sample.bin");
        EXPECT_EQ(binSize % 4, 0u);
    }

    TEST_F(GltfModelExporterTests, AccessorsCoverEveryVertexAndIndex)
    {
        const auto model = loadModel();
        const auto gltf = exportAndRead(model);

        const auto& primitive = gltf["meshes"][0]["primitives"][0];
        const auto& accessors = gltf["accessors"];

        const auto position =
            accessors[primitive["attributes"]["POSITION"].get<int>()];

        EXPECT_EQ(position["count"], model.vertexCount());
        EXPECT_EQ(position["type"], "VEC3");
        EXPECT_TRUE(position.contains("min"));
        EXPECT_TRUE(position.contains("max"));

        std::size_t indexTotal = 0;

        for (const auto& p : gltf["meshes"][0]["primitives"])
        {
            indexTotal += accessors[p["indices"].get<int>()]["count"]
                .get<std::size_t>();
        }

        EXPECT_EQ(indexTotal, model.indexCount());
    }

    TEST_F(GltfModelExporterTests, MaterialReferencesPngImage)
    {
        const auto gltf = exportAndRead(loadModel());

        const auto& primitive = gltf["meshes"][0]["primitives"][0];
        ASSERT_TRUE(primitive.contains("material"));

        const auto& material =
            gltf["materials"][primitive["material"].get<int>()];

        const int texture =
            material["pbrMetallicRoughness"]["baseColorTexture"]["index"];

        const int image = gltf["textures"][texture]["source"];

        EXPECT_EQ(gltf["images"][image]["uri"], "textures/100.png");
    }

    TEST_F(GltfModelExporterTests, YUpConvertsPositions)
    {
        const auto model = loadModel();

        options.coordinateSystem = GltfCoordinateSystem::Native;
        const auto native = exportAndRead(model);

        std::filesystem::remove_all(outputPath);

        options.coordinateSystem = GltfCoordinateSystem::YUp;
        const auto yUp = exportAndRead(model);

        const auto& nativeMax = native["accessors"][0]["max"];
        const auto& nativeMin = native["accessors"][0]["min"];
        const auto& yUpMax = yUp["accessors"][0]["max"];

        // (x, y, z) -> (x, z, -y)
        EXPECT_FLOAT_EQ(yUpMax[0].get<float>(), nativeMax[0].get<float>());
        EXPECT_FLOAT_EQ(yUpMax[1].get<float>(), nativeMax[2].get<float>());
        EXPECT_FLOAT_EQ(yUpMax[2].get<float>(), -nativeMin[1].get<float>());
    }

    TEST_F(GltfModelExporterTests, RejectsInvalidFilenameStem)
    {
        options.filenameStem = "../escape";

        const auto result = GltfModelExporter::exportModel(
            loadModel(), index, outputPath, options);

        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::InvalidArgument);
    }

    TEST_F(GltfModelExporterTests, FailsWhenTextureIsNotIndexed)
    {
        index.clear();

        const auto result = GltfModelExporter::exportModel(
            loadModel(), index, outputPath, options);

        ASSERT_FALSE(result);
        EXPECT_NE(result.error().message.find("Texture FileDataID 100"),
            std::string::npos);
    }
}
