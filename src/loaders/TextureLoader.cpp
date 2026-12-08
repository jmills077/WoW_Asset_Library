#include "wow/loaders/TextureLoader.h"

#include <utility>

#include "wow/core/Try.h"
#include "wow/io/BinaryFile.h"
#include "wow/formats/blp/BlpDecoder.h"
#include "wow/formats/blp/BlpParser.h"

namespace wow::loaders
{
    core::Result<LoadedTexture> TextureLoader::loadBlp(
        std::span<const std::byte> data)
    {
        WOW_TRY(const auto texture,
            formats::blp::BlpParser::parse(data),
            "BLP parsing");

        WOW_TRY(auto image,
            formats::blp::BlpDecoder::decodeMipmap(texture, 0),
            "BLP decoding");

        return core::Result<LoadedTexture>::success(
            LoadedTexture{ std::move(image), data.size() });
    }

    core::Result<LoadedTexture> TextureLoader::loadBlp(
        const std::filesystem::path& path)
    {
        WOW_TRY(const auto file,
            io::BinaryFile::load(path),
            "file loading");

        return loadBlp(file.data());
    }
}
