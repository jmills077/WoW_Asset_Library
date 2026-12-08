#include "wow/loaders/M2ModelLoader.h"

#include <string>
#include <string_view>
#include <utility>

#include "wow/core/Error.h"
#include "wow/core/Try.h"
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
    core::Result<assembly::ResolvedM2Model>
        M2ModelLoader::load(
            std::span<const std::byte> m2Data,
            std::span<const std::byte> skinData)
    {
        namespace m2 = formats::m2;
        namespace skin = formats::skin;

        // Native M2 records.
        WOW_TRY(const auto container,
            m2::M2ContainerParser::parse(m2Data),
            "M2 container parsing");

        const auto modelData = container.modelData();

        WOW_TRY(const auto header,
            m2::M2HeaderParser::parse(modelData),
            "M2 header parsing");

        WOW_TRY(const auto vertices,
            m2::M2VertexParser::parse(modelData, header.vertices),
            "M2 vertex parsing");

        WOW_TRY(const auto materials,
            m2::M2MaterialParser::parse(modelData, header.materials),
            "M2 material parsing");

        WOW_TRY(const auto textures,
            m2::M2TextureParser::parse(modelData, header.textures),
            "M2 texture parsing");

        WOW_TRY(const auto textureLookup,
            m2::M2LookupParser::parse(modelData, header.textureLookup),
            "M2 texture lookup parsing");

        // Native SKIN records.
        WOW_TRY(const auto skinHeader,
            skin::SkinHeaderParser::parse(skinData),
            "SKIN header parsing");

        WOW_TRY(const auto topology,
            skin::SkinTopologyParser::parse(skinData, skinHeader),
            "SKIN topology parsing");

        WOW_TRY(const auto submeshes,
            skin::SkinSubmeshParser::parse(
                skinData, skinHeader.submeshes),
            "SKIN submesh parsing");

        WOW_TRY(const auto textureUnits,
            skin::SkinTextureUnitParser::parse(
                skinData, skinHeader.textureUnits),
            "SKIN texture unit parsing");

        const assembly::M2ModelAssemblyInput input
        {
            header,
            vertices,
            topology,
            submeshes,
            textureUnits,
            materials,
            textures,
            textureLookup,
            container.textureFileIds()
        };

        WOW_TRY(auto model,
            assembly::M2ModelAssembler::assemble(input),
            "M2 model assembly");

        return core::Result<assembly::ResolvedM2Model>::success(
            std::move(model));
    }

    core::Result<assembly::ResolvedM2Model>
        M2ModelLoader::load(
            const std::filesystem::path& m2Path,
            const std::filesystem::path& skinPath)
    {
        WOW_TRY(const auto m2File,
            io::BinaryFile::load(m2Path),
            "M2 file loading");

        WOW_TRY(const auto skinFile,
            io::BinaryFile::load(skinPath),
            "SKIN file loading");

        return load(m2File.data(), skinFile.data());
    }
}
