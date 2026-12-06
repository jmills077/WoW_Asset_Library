#include "SkinInspector.h"

#include <array>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"
#include "wow/formats/skin/SkinHeader.h"
#include "wow/formats/skin/SkinHeaderParser.h"

namespace wow::tools
{
    namespace
    {
        using formats::m2::M2Array;
        using namespace formats::skin;

        void printError(const core::Error& error)
        {
            std::cerr
                << "Error: " << error.message << '\n'
                << "Error code: "
                << static_cast<unsigned int>(error.code)
                << '\n';

            if (error.offset)
            {
                std::cerr
                    << "Offset: "
                    << error.offset.value()
                    << " (0x"
                    << std::hex
                    << error.offset.value()
                    << std::dec
                    << ")\n";
            }
        }

        void printHeaderInfo(
            const SkinHeader& header,
            std::size_t fileSize)
        {
            std::cout
                << "\n========================================\n"
                << "SKIN header\n"
                << "========================================\n\n";

            std::cout
                << "Magic:              "
                << header.magic.toString() << '\n'
                << "File size:          "
                << fileSize << " bytes\n"
                << "Header size:        "
                << header.headerSize() << " bytes\n"
                << "Bone count field:   "
                << header.boneCount << '\n';
        }

        void printArrayDescriptors(
            const SkinHeader& header)
        {
            struct ArrayInfo
            {
                const char* name;
                const M2Array& array;
                std::size_t recordSize;
            };

            const std::array arrays{
                ArrayInfo{
                    "Vertex lookup",
                    header.vertexLookup,
                    SkinVertexLookupRecordSize
                },
                ArrayInfo{
                    "Triangle indices",
                    header.triangleIndices,
                    SkinTriangleIndexRecordSize
                },
                ArrayInfo{
                    "Bone indices",
                    header.boneIndices,
                    SkinBoneIndexRecordSize
                },
                ArrayInfo{
                    "Submeshes",
                    header.submeshes,
                    SkinSubmeshRecordSize
                },
                ArrayInfo{
                    "Texture units",
                    header.textureUnits,
                    SkinTextureUnitRecordSize
                },
                ArrayInfo{
                    "Shadow batches",
                    header.shadowBatches,
                    0
                }
            };

            std::cout
                << "\n========================================\n"
                << "SKIN array descriptors\n"
                << "========================================\n\n";

            std::cout
                << std::left
                << std::setw(22) << "Array"
                << std::right
                << std::setw(10) << "Count"
                << std::setw(10) << "Offset"
                << std::setw(10) << "Stride"
                << std::setw(10) << "Bytes"
                << std::setw(10) << "End"
                << '\n';

            std::cout << std::string(72, '-') << '\n';

            for (const auto& info : arrays)
            {
                std::cout
                    << std::left
                    << std::setw(22) << info.name
                    << std::right
                    << std::setw(10) << info.array.count
                    << std::setw(10) << info.array.offset;

                if (info.recordSize == 0)
                {
                    std::cout
                        << std::setw(10) << "Unknown"
                        << std::setw(10) << "-"
                        << std::setw(10) << "-"
                        << '\n';

                    continue;
                }

                const auto sizeResult =
                    info.array.byteSize(info.recordSize);

                if (!sizeResult)
                {
                    std::cout
                        << std::setw(10) << info.recordSize
                        << std::setw(10) << "Invalid"
                        << std::setw(10) << "-"
                        << '\n';

                    continue;
                }

                const auto byteSize =
                    sizeResult.value();

                std::cout
                    << std::setw(10) << info.recordSize
                    << std::setw(10) << byteSize;

                if (info.array.empty())
                {
                    std::cout
                        << std::setw(10) << "-";
                }
                else
                {
                    const auto endOffset =
                        static_cast<std::size_t>(
                            info.array.offset) + byteSize;

                    std::cout
                        << std::setw(10) << endOffset;
                }

                std::cout << '\n';
            }
        }

        void printGeometrySummary(
            const SkinHeader& header)
        {
            std::cout
                << "\n========================================\n"
                << "SKIN geometry summary\n"
                << "========================================\n\n";

            std::cout
                << "Vertex lookup entries: "
                << header.vertexLookup.count << '\n'
                << "Triangle indices:      "
                << header.triangleIndices.count << '\n'
                << "Complete triangles:    "
                << header.triangleIndices.count / 3 << '\n'
                << "Remaining indices:     "
                << header.triangleIndices.count % 3 << '\n'
                << "Bone index records:    "
                << header.boneIndices.count << '\n'
                << "Submeshes:             "
                << header.submeshes.count << '\n'
                << "Texture units:         "
                << header.textureUnits.count << '\n'
                << "Shadow batches:        "
                << header.shadowBatches.count << '\n';

            if (header.triangleIndices.count % 3 != 0)
            {
                std::cout
                    << "\nWarning: Triangle index count "
                    << "is not divisible by three.\n";
            }

            if (header.vertexLookup.count !=
                header.boneIndices.count)
            {
                std::cout
                    << "\nWarning: Vertex lookup and "
                    << "bone index counts differ.\n";
            }
        }
    }

    int runSkinInspector(
        const std::filesystem::path& path)
    {
        std::cout
            << "========================================\n"
            << "WoW SKIN Inspector\n"
            << "========================================\n\n"
            << "File: " << path.string() << '\n';

        const auto fileResult =
            io::BinaryFile::load(path);

        if (!fileResult)
        {
            printError(fileResult.error());

            std::cerr
                << "\nFile loading: FAILED\n";

            return 1;
        }

        const auto& file = fileResult.value();

        const auto headerResult =
            SkinHeaderParser::parse(file.data());

        if (!headerResult)
        {
            printError(headerResult.error());

            std::cerr
                << "\nError offsets are relative "
                << "to the beginning of the SKIN file.\n"
                << "SKIN header validation: FAILED\n";

            return 1;
        }

        const auto& header = headerResult.value();

        printHeaderInfo(header, file.size());
        printArrayDescriptors(header);
        printGeometrySummary(header);

        std::cout
            << "\n========================================\n"
            << "SKIN header validation: PASSED\n"
            << "========================================\n";

        return 0;
    }
}