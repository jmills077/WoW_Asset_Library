#include <wow/formats/blp/BlpDecoder.h>
#include <wow/codecs/bc/BcDecoder.h>

namespace wow::formats::blp
{
    using assets::Image;
    using assets::TextureFormat;

    using core::Error;
    using core::ErrorCode;
    using core::Result;

    using codecs::bc::BcDecoder;
    using codecs::bc::Bc1AlphaMode;

    Result<Image> BlpDecoder::decodeMipmap(
        const BlpTexture& texture,
        std::size_t level
    )
    {
        auto dataResult = texture.mipmapData(level);

        if (!dataResult)
        {
            return Result<Image>::failure(
                dataResult.error()
            );
        }

        const auto& mipmap =
            texture.mipmaps()[level];

        const auto data = dataResult.value();

        switch (texture.format())
        {
        case TextureFormat::BC1:
        {
            const auto alphaMode =
                texture.header().alphaDepth == 1
                ? Bc1AlphaMode::OneBitAlpha
                : Bc1AlphaMode::Opaque;

            return BcDecoder::decodeImage(
                data,
                mipmap.width,
                mipmap.height,
                TextureFormat::BC1,
                alphaMode
            );
        }

        case TextureFormat::BC2:
        case TextureFormat::BC3:
        {
            return BcDecoder::decodeImage(
                data,
                mipmap.width,
                mipmap.height,
                texture.format()
            );
        }

        default:
        {
            return Result<Image>::failure(
                Error{
                    ErrorCode::UnsupportedFormat,
                    "BLP texture decoding is not supported "
                    "for this format.",
                    std::nullopt
                }
            );
        }
        }
    }
}