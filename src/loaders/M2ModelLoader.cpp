#include "wow/loaders/M2ModelLoader.h"

#include <string>
#include <string_view>
#include <utility>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"

#include "wow/formats/m2/M2ContainerParser.h"
#include "wow/formats/m2/M2HeaderParser.h"
#include "wow/formats/m2/M2VertexParser.h"
#include "wow/formats/m2/M2MaterialParser.h"
#include "wow/formats/m2/M2TextureParser.h"
#include "wow/formats/m2/M2LookupParser.h"

#include "wow/formats/skin/SkinHeaderParser.h"
#include "wow/formats/skin/SkinTopologyParser.h"
#include "wow/formats/skin/SkinSubmeshParser.h"
#include "wow/formats/skin/SkinTextureUnitParser.h"

#include "wow/assembly/M2ModelAssemblyInput.h"
#include "wow/assembly/M2ModelAssembler.h"

namespace wow::loaders
{
    namespace
    {
        using Result =
            core::Result<assembly::ResolvedM2Model>;

        core::Error withContext(
            std::string_view context,
            core::Error error)
        {
            error.message =
                std::string(context) +
                ": " +
                error.message;

            return error;
        }
    }

    core::Result<assembly::ResolvedM2Model>
        M2ModelLoader::load(
            std::span<const std::byte> m2Data,
            std::span<const std::byte> skinData)
    {
        // 1. Parse the M2 container.
        const auto containerResult =
            formats::m2::M2ContainerParser::parse(
                m2Data);

        if (!containerResult)
        {
            return Result::failure(
                withContext(
                    "M2 container parsing",
                    containerResult.error()));
        }

        const auto& container =
            containerResult.value();

        const auto modelData =
            container.modelData();

        // 2. Parse the native MD20 header.
        const auto headerResult =
            formats::m2::M2HeaderParser::parse(
                modelData);

        if (!headerResult)
        {
            return Result::failure(
                withContext(
                    "M2 header parsing",
                    headerResult.error()));
        }

        const auto& header =
            headerResult.value();

        // 3. Parse M2 vertices.
        const auto vertexResult =
            formats::m2::M2VertexParser::parse(
                modelData,
                header.vertices);

        if (!vertexResult)
        {
            return Result::failure(
                withContext(
                    "M2 vertex parsing",
                    vertexResult.error()));
        }

        // 4. Parse native materials.
        const auto materialResult =
            formats::m2::M2MaterialParser::parse(
                modelData,
                header.materials);

        if (!materialResult)
        {
            return Result::failure(
                withContext(
                    "M2 material parsing",
                    materialResult.error()));
        }

        // 5. Parse native textures.
        const auto textureResult =
            formats::m2::M2TextureParser::parse(
                modelData,
                header.textures);

        if (!textureResult)
        {
            return Result::failure(
                withContext(
                    "M2 texture parsing",
                    textureResult.error()));
        }

        // 6. Parse the texture lookup table.
        const auto textureLookupResult =
            formats::m2::M2LookupParser::parse(
                modelData,
                header.textureLookup);

        if (!textureLookupResult)
        {
            return Result::failure(
                withContext(
                    "M2 texture lookup parsing",
                    textureLookupResult.error()));
        }

        // 7. Parse the SKIN header.
        const auto skinHeaderResult =
            formats::skin::SkinHeaderParser::parse(
                skinData);

        if (!skinHeaderResult)
        {
            return Result::failure(
                withContext(
                    "SKIN header parsing",
                    skinHeaderResult.error()));
        }

        const auto& skinHeader =
            skinHeaderResult.value();

        // 8. Parse SKIN topology.
        const auto topologyResult =
            formats::skin::SkinTopologyParser::parse(
                skinData,
                skinHeader);

        if (!topologyResult)
        {
            return Result::failure(
                withContext(
                    "SKIN topology parsing",
                    topologyResult.error()));
        }

        // 9. Parse SKIN submeshes.
        const auto submeshResult =
            formats::skin::SkinSubmeshParser::parse(
                skinData,
                skinHeader.submeshes);

        if (!submeshResult)
        {
            return Result::failure(
                withContext(
                    "SKIN submesh parsing",
                    submeshResult.error()));
        }

        // 10. Parse SKIN texture units.
        const auto textureUnitResult =
            formats::skin::SkinTextureUnitParser::parse(
                skinData,
                skinHeader.textureUnits);

        if (!textureUnitResult)
        {
            return Result::failure(
                withContext(
                    "SKIN texture unit parsing",
                    textureUnitResult.error()));
        }

        // 11. Construct the assembly input.
        const assembly::M2ModelAssemblyInput input
        {
            header,
            vertexResult.value(),
            topologyResult.value(),
            submeshResult.value(),
            textureUnitResult.value(),
            materialResult.value(),
            textureResult.value(),
            textureLookupResult.value(),
            container.textureFileIds()
        };

        // 12. Assemble the complete static model.
        auto assemblyResult =
            assembly::M2ModelAssembler::assemble(
                input);

        if (!assemblyResult)
        {
            return Result::failure(
                withContext(
                    "M2 model assembly",
                    assemblyResult.error()));
        }

        return assemblyResult;
    }

    core::Result<assembly::ResolvedM2Model>
        M2ModelLoader::load(
            const std::filesystem::path& m2Path,
            const std::filesystem::path& skinPath)
    {
        const auto m2FileResult =
            io::BinaryFile::load(m2Path);

        if (!m2FileResult)
        {
            return Result::failure(
                withContext(
                    "M2 file loading",
                    m2FileResult.error()));
        }

        const auto skinFileResult =
            io::BinaryFile::load(skinPath);

        if (!skinFileResult)
        {
            return Result::failure(
                withContext(
                    "SKIN file loading",
                    skinFileResult.error()));
        }

        return load(
            m2FileResult.value().data(),
            skinFileResult.value().data());
    }
}