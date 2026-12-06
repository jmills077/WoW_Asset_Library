#include "M2Inspector.h"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <span>
#include <string>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"
#include "wow/io/BinaryReader.h"
#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2ContainerParser.h"

namespace wow::tools
{
    namespace
    {
        using formats::m2::M2Container;
        using formats::m2::M2ContainerType;
        using formats::m2::M2ContainerParser;

        void printError(const core::Error& error)
        {
            std::cerr
                << "Error: " << error.message << '\n'
                << "Error code: "
                << static_cast<std::uint32_t>(error.code)
                << '\n';

            if (error.offset.has_value())
            {
                std::cerr
                    << "Byte offset: "
                    << error.offset.value()
                    << " (0x"
                    << std::hex
                    << error.offset.value()
                    << std::dec
                    << ")\n";
            }
        }

        void printFileIds(
            const char* label,
            std::span<const std::uint32_t> ids)
        {
            std::cout << label << ": ";

            if (ids.empty())
            {
                std::cout << "None\n";
                return;
            }

            std::cout
                << ids.size()
                << '\n';

            for (std::size_t i = 0; i < ids.size(); ++i)
            {
                std::cout
                    << "  [" << i << "] "
                    << ids[i]
                    << '\n';
            }
        }

        void printContainerInfo(
            const M2Container& container)
        {
            const auto typeName =
                container.type() == M2ContainerType::Chunked
                ? "Chunked (MD21)"
                : "Legacy (MD20)";

            std::cout
                << "Container type: " << typeName << '\n'
                << "File size:      "
                << container.dataSize() << " bytes\n"
                << "Model offset:   "
                << container.modelOffset() << '\n'
                << "Model size:     "
                << container.modelSize() << " bytes\n";

            const io::BinaryReader modelReader{
                container.modelData()
            };

            const auto version =
                modelReader.readAt<std::uint32_t>(4);

            if (version)
            {
                std::cout
                    << "Model version:  "
                    << version.value()
                    << '\n';
            }
        }

        void printChunks(
            const M2Container& container)
        {
            const auto chunks = container.chunks();

            std::cout
                << "\n========================================\n"
                << "Chunk inventory\n"
                << "========================================\n\n";

            std::cout
                << "Total chunks: "
                << chunks.size()
                << "\n\n";

            if (chunks.empty())
            {
                std::cout
                    << "No top-level chunks "
                    << "(legacy container).\n";

                return;
            }

            std::cout
                << std::left
                << std::setw(10) << "ID"
                << std::setw(18) << "Header offset"
                << std::setw(18) << "Payload offset"
                << "Payload size\n";

            std::cout
                << std::string(60, '-')
                << '\n';

            for (const auto& chunk : chunks)
            {
                std::cout
                    << std::left
                    << std::setw(10)
                    << chunk.id.toString()
                    << std::setw(18)
                    << chunk.headerOffset
                    << std::setw(18)
                    << chunk.payloadOffset
                    << chunk.payloadSize
                    << '\n';
            }
        }

        void printDependencies(
            const M2Container& container)
        {
            std::cout
                << "\n========================================\n"
                << "External dependencies\n"
                << "========================================\n\n";

            printFileIds(
                "Skin FileDataIDs",
                container.skinFileIds());

            std::cout << '\n';

            printFileIds(
                "Texture FileDataIDs",
                container.textureFileIds());

            std::cout << '\n';

            printFileIds(
                "Bone FileDataIDs",
                container.boneFileIds());

            std::cout << '\n';

            const auto skeletonId =
                container.skeletonFileId();

            std::cout << "Skeleton FileDataID: ";

            if (skeletonId.has_value())
            {
                std::cout << skeletonId.value();
            }
            else
            {
                std::cout << "None";
            }

            std::cout << "\n\n";

            const auto animations =
                container.animationReferences();

            std::cout << "Animation references: ";

            if (animations.empty())
            {
                std::cout << "None\n";
                return;
            }

            std::cout
                << animations.size()
                << "\n\n";

            std::cout
                << std::left
                << std::setw(10) << "Index"
                << std::setw(16) << "Animation ID"
                << std::setw(16) << "Variation ID"
                << "FileDataID\n";

            std::cout
                << std::string(56, '-')
                << '\n';

            for (std::size_t i = 0;
                i < animations.size();
                ++i)
            {
                const auto& reference = animations[i];

                std::cout
                    << std::left
                    << std::setw(10) << i
                    << std::setw(16)
                    << reference.animationId
                    << std::setw(16)
                    << reference.variationId
                    << reference.fileDataId
                    << '\n';
            }
        }
    }

    int runM2Inspector(
        const std::filesystem::path& path)
    {
        std::cout
            << "WoW M2 Inspector\n"
            << "----------------\n\n"
            << "File: "
            << path.string()
            << "\n\n";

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

        const auto containerResult =
            M2ContainerParser::parse(file.data());

        if (!containerResult)
        {
            printError(containerResult.error());

            std::cerr
                << "\nContainer validation: FAILED\n";

            return 1;
        }

        const auto& container =
            containerResult.value();

        printContainerInfo(container);
        printChunks(container);
        printDependencies(container);

        std::cout
            << "\n========================================\n"
            << "Container validation: PASSED\n"
            << "========================================\n";

        return 0;
    }
}