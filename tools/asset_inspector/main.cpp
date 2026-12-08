#include <wow/io/BinaryFile.h>
#include <wow/formats/blp/BlpParser.h>
#include <wow/formats/blp/BlpDecoder.h>
#include <wow/formats/tga/TgaWriter.h>

#include "BlpInventory.h"
#include "M2Inspector.h"
#include "SkinInspector.h"
#include "M2ObjExporter.h"
#include "ModelInspector.h"
#include "ManifestInspector.h"
#include "ModelObjExporter.h"
#include "ModelGltfExporter.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <system_error>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using namespace wow::formats::blp;
    using wow::io::BinaryFile;

    const char* textureFormatName(
        wow::assets::TextureFormat format
    )
    {
        using wow::assets::TextureFormat;

        switch (format)
        {
        case TextureFormat::Indexed8:
            return "Indexed8";

        case TextureFormat::BC1:
            return "BC1 / DXT1";

        case TextureFormat::BC2:
            return "BC2 / DXT3";

        case TextureFormat::BC3:
            return "BC3 / DXT5";

        case TextureFormat::BGRA8:
            return "BGRA8";

        case TextureFormat::RGBA8:
            return "RGBA8";

        default:
            return "Unknown";
        }
    }

    bool exportBlpMipmaps(
        const wow::formats::blp::BlpTexture& texture,
        const std::filesystem::path& sourcePath
    )
    {
        using wow::formats::blp::BlpDecoder;
        using wow::formats::tga::TgaWriter;

        namespace fs = std::filesystem;

        const auto outputDirectory =
            fs::path{ WOW_RESOURCE_DIR } /
            "generated" /
            "textures" /
            sourcePath.stem();

        std::error_code ec;

        fs::create_directories(outputDirectory, ec);

        if (ec)
        {
            std::cerr
                << "Failed to create output directory: "
                << ec.message()
                << '\n';

            return false;
        }

        std::cout << "\nExporting mipmaps:\n";

        for (const auto& mipmap : texture.mipmaps())
        {
            auto imageResult = BlpDecoder::decodeMipmap(
                texture,
                mipmap.level
            );

            if (!imageResult)
            {
                std::cerr
                    << "Decode failed for mipmap "
                    << mipmap.level
                    << ": "
                    << imageResult.error().message
                    << '\n';

                return false;
            }

            const auto& image = imageResult.value();

            const auto outputPath =
                outputDirectory /
                (
                    "mip_" +
                    std::to_string(mipmap.level) +
                    ".tga"
                    );

            auto writeResult = TgaWriter::write(
                image,
                outputPath
            );

            if (!writeResult)
            {
                std::cerr
                    << "Export failed: "
                    << writeResult.error().message
                    << '\n';

                return false;
            }

            std::cout
                << "  Mip " << mipmap.level
                << ": "
                << image.width()
                << " x "
                << image.height()
                << " -> "
                << outputPath.filename().string()
                << '\n';
        }

        std::cout
            << "Export directory: "
            << outputDirectory.string()
            << '\n';

        return true;
    }

    bool inspectBlp(const std::filesystem::path& path)
    {
        auto fileResult = BinaryFile::load(path);

        if (!fileResult)
        {
            std::cerr << "File loading failed: "
                << fileResult.error().message
                << '\n';

            return false;
        }

        const auto& file = fileResult.value();

        auto textureResult =
            BlpParser::parse(file.data());

        if (!textureResult)
        {
            const auto& error = textureResult.error();

            std::cerr << "BLP parsing failed: "
                << error.message << '\n';

            if (error.offset)
            {
                std::cerr << "Error offset: "
                    << *error.offset << '\n';
            }

            return false;
        }

        const auto& texture = textureResult.value();
        const auto& header = texture.header();

        std::cout << "Size: "
            << file.size() << " bytes\n";

        std::cout << "Magic: BLP2\n";

        std::cout << "Type: "
            << static_cast<std::uint32_t>(header.type)
            << '\n';

        std::cout << "Encoding: "
            << static_cast<unsigned int>(header.encoding)
            << '\n';

        std::cout << "Alpha depth: "
            << +header.alphaDepth << '\n';

        std::cout << "Alpha encoding: "
            << +header.alphaEncoding << '\n';

        std::cout << "Has mipmaps: "
            << +header.hasMipmaps << '\n';

        std::cout << "Width: "
            << header.width << '\n';

        std::cout << "Height: "
            << header.height << '\n';

        std::cout << "Mipmap count: "
            << header.mipmapCount() << '\n';

        std::cout << "\nMipmap table:\n\n";

        std::cout << std::left
            << std::setw(8) << "Level"
            << std::setw(10) << "Width"
            << std::setw(10) << "Height"
            << std::setw(12) << "Offset"
            << std::setw(12) << "Size"
            << '\n';

        std::uint64_t totalPayloadSize = 0;

        for (std::size_t i = 0; i < BlpMaxMipmaps; ++i)
        {
            const auto offset = header.mipmapOffsets[i];
            const auto size = header.mipmapSizes[i];

            if (offset == 0 && size == 0)
            {
                continue;
            }

            const auto width =
                std::max(1u, header.width >> i);

            const auto height =
                std::max(1u, header.height >> i);

            std::cout << std::left
                << std::setw(8) << i
                << std::setw(10) << width
                << std::setw(10) << height
                << std::setw(12) << offset
                << std::setw(12) << size
                << '\n';

            totalPayloadSize += size;
        }

        const auto accountedSize =
            Blp2DataOffset + totalPayloadSize;

        std::cout << "\nHeader and palette: "
            << Blp2DataOffset << " bytes\n";

        std::cout << "Total mipmap payload: "
            << totalPayloadSize << " bytes\n";

        std::cout << "Total accounted size: "
            << accountedSize << " bytes\n";

        std::cout << "File size matches: "
            << std::boolalpha
            << (accountedSize == file.size())
            << '\n';

        std::cout << "\nParsed texture:\n";

        std::cout << "Format: "
            << textureFormatName(texture.format())
            << '\n';

        std::cout << "Owned payload size: "
            << texture.dataSize()
            << " bytes\n";

        std::cout << "Validated mipmaps: "
            << texture.mipmapCount()
            << '\n';

        bool payloadsMatch = true;

        for (const auto& mipmap : texture.mipmaps())
        {
            auto mipmapResult =
                texture.mipmapData(mipmap.level);

            if (!mipmapResult)
            {
                payloadsMatch = false;
                break;
            }

            const auto extracted = mipmapResult.value();

            const auto original = file.data().subspan(
                header.mipmapOffsets[mipmap.level],
                header.mipmapSizes[mipmap.level]
            );

            if (!std::equal(
                extracted.begin(),
                extracted.end(),
                original.begin(),
                original.end()
            ))
            {
                payloadsMatch = false;
                break;
            }
        }

        std::cout << "Payloads match original: "
            << std::boolalpha
            << payloadsMatch
            << '\n';

        if (!payloadsMatch)
        {
            return false;
        }

        return exportBlpMipmaps(
            texture,
            file.path()
        );
    }
}

int main(int argc, char* argv[])
{
    if (argc > 1)
    {
        const std::string_view command = argv[1];

        if (command == "--blp-inventory" && argc == 3)
        {
            return wow::tools::runBlpInventory(
                std::filesystem::path{ argv[2] }
            );
        }
        
        if (command == "--m2-inspect" && argc == 3)
        {
            return wow::tools::runM2Inspector(
                std::filesystem::path{ argv[2] });
        }

        if (command == "--skin-inspect")
        {
            if (argc == 3)
            {
                return wow::tools::runSkinInspector(
                    std::filesystem::path{ argv[2] });
            }

            if (argc == 4)
            {
                return wow::tools::runSkinInspector(
                    std::filesystem::path{ argv[2] },
                    std::filesystem::path{ argv[3] });
            }
        }

        if (command == "--m2-export-obj" && argc == 5)
        {
            return wow::tools::runM2ObjExporter(
                std::filesystem::path{ argv[2] },
                std::filesystem::path{ argv[3] },
                std::filesystem::path{ argv[4] });
        }

        if (argc >= 2 &&
            std::string_view(argv[1]) == "--model-inspect")
        {
            if (argc != 4)
            {
                std::cerr
                    << "Usage: wow_asset_inspector "
                    << "--model-inspect <m2> <skin>\n";

                return 1;
            }

            return wow::tools::runModelInspector(
                argv[2],
                argv[3]);
        }

        if (std::string_view{ argv[1] } == "--manifest-inspect")
        {
            if (argc != 4)
            {
                std::cerr
                    << "Usage:\n"
                    << "  wow_asset_inspector "
                    << "--manifest-inspect "
                    << "<manifest-path> "
                    << "<export-root>\n";

                return 1;
            }

            return wow::tools::runManifestInspector(
                argv[2],
                argv[3]);
        }

        if (argc >= 2 &&
            std::string_view(argv[1]) == "--model-export-obj")
        {
            if (argc != 6)
            {
                std::cerr
                    << "Usage:\n"
                    << "  wow_asset_inspector "
                    << "--model-export-obj "
                    << "<m2-file> "
                    << "<manifest-file> "
                    << "<export-root> "
                    << "<output-directory>\n";

                return 1;
            }

            return wow::tools::runModelObjExporter(
                argv[2],
                argv[3],
                argv[4],
                argv[5]);
        }

        if (argc >= 2 &&
            std::string_view(argv[1]) == "--model-export-gltf")
        {
            if (argc != 6)
            {
                std::cerr
                    << "Usage:\n"
                    << "  wow_asset_inspector "
                    << "--model-export-gltf "
                    << "<m2-file> "
                    << "<manifest-file> "
                    << "<export-root> "
                    << "<output-directory>\n";

                return 1;
            }

            return wow::tools::runModelGltfExporter(
                argv[2],
                argv[3],
                argv[4],
                argv[5]);
        }

        std::cout
            << "Usage:\n"
            << "  wow_asset_inspector\n"
            << "  wow_asset_inspector --blp-inventory <directory>\n"
            << "  wow_asset_inspector --m2-inspect <file>\n"
            << "  wow_asset_inspector --skin-inspect <skin-file> [m2-file]\n"
            << "  wow_asset_inspector --m2-export-obj <m2-file> <skin-file> <output-obj>\n"
            << "  wow_asset_inspector --model-inspect <m2> <skin>\n"
            << "  wow_asset_inspector --manifest-inspect <manifest-path> <export-root>\n"
            << "  wow_asset_inspector --model-export-obj <m2-file> <manifest-file> <export-root> <output-directory>\n"
            << "  wow_asset_inspector --model-export-gltf <m2-file> <manifest-file> <export-root> <output-directory>\n";

        return command == "--help" && argc == 2
            ? 0
            : 1;
    }

    std::cout << "WoW Asset Inspector\n";
    std::cout << "-------------------\n\n";

    const auto directory =
        std::filesystem::path{ WOW_RESOURCE_DIR }
    / "test_assets";

    std::vector<std::filesystem::path> files;

    std::error_code ec;

    std::filesystem::directory_iterator iterator(
        directory, ec
    );

    const std::filesystem::directory_iterator end;

    while (!ec && iterator != end)
    {
        const auto& entry = *iterator;

        if (entry.is_regular_file(ec) &&
            entry.path().extension() == ".blp")
        {
            files.push_back(entry.path());
        }

        if (!ec)
        {
            iterator.increment(ec);
        }
    }

    if (ec)
    {
        std::cerr << "Directory scan failed: "
            << ec.message() << '\n';

        return 1;
    }

    std::sort(files.begin(), files.end());

    std::cout << "Discovered "
        << files.size()
        << " BLP files.\n";

    std::size_t succeeded = 0;
    std::size_t failed = 0;

    for (const auto& path : files)
    {
        std::cout << "\n"
            << "========================================\n";

        std::cout << "File: "
            << path.filename().string()
            << '\n';

        std::cout
            << "========================================\n\n";

        if (inspectBlp(path))
        {
            ++succeeded;
        }
        else
        {
            ++failed;
        }
    }

    std::cout << "\n"
        << "========================================\n";

    std::cout << "Inspection summary\n";
    std::cout << "========================================\n";

    std::cout << "Discovered: " << files.size() << '\n';
    std::cout << "Succeeded:  " << succeeded << '\n';
    std::cout << "Failed:     " << failed << '\n';

    return failed == 0 && !files.empty() ? 0 : 1;
}