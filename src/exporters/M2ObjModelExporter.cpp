#include "wow/exporters/M2ObjModelExporter.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "wow/core/ErrorCode.h"
#include "wow/assembly/M2VertexShader.h"
#include "wow/assembly/M2PixelShader.h"
#include "wow/exporters/ObjModelExporter.h"

namespace wow::exporters
{
    namespace
    {
        using ExportResult =
            core::Result<ObjModelExportReport>;

        using ValidationResult =
            core::Result<void>;

        core::Error withContext(
            core::Error error,
            std::string_view operation)
        {
            error.message =
                "OBJ model export [" +
                std::string(operation) +
                "]: " +
                error.message;

            return error;
        }

        ValidationResult batchError(
            std::size_t batchIndex,
            std::string_view message,
            core::ErrorCode code =
            core::ErrorCode::UnsupportedFormat)
        {
            return ValidationResult::failure({
                code,
                "Render batch " +
                    std::to_string(batchIndex) +
                    ": " +
                    std::string(message),
                std::nullopt
                });
        }

        ValidationResult validateNativeRendering(
            const assembly::ResolvedM2Model& resolved)
        {
            const auto batches =
                resolved.model.renderBatches();

            const auto& nativeBatches =
                resolved.resolvedRenderBatches;

            if (batches.size() != nativeBatches.size())
            {
                return ValidationResult::failure({
                    core::ErrorCode::InvalidData,
                    "Generic and native render batch "
                    "counts do not match.",
                    std::nullopt
                    });
            }

            for (std::size_t i = 0;
                i < nativeBatches.size();
                ++i)
            {
                const auto& native =
                    nativeBatches[i];

                if (native.nativeBatchIndex != i)
                {
                    return batchError(
                        i,
                        "Native batch index does not match "
                        "its array position.",
                        core::ErrorCode::InvalidData);
                }

                if (native.batch != batches[i])
                {
                    return batchError(
                        i,
                        "Native and generic render "
                        "batches do not match.",
                        core::ErrorCode::InvalidData);
                }

                if (native.resolvedMaterial.state !=
                    native.batch.material)
                {
                    return batchError(
                        i,
                        "Resolved material state does not "
                        "match the render batch.",
                        core::ErrorCode::InvalidData);
                }

                if (!native.isFullyResolved())
                {
                    return batchError(
                        i,
                        "Native rendering configuration "
                        "is not fully resolved.");
                }

                if (native.shaderSelection.vertexShader !=
                    assembly::M2VertexShader::Diffuse_T1)
                {
                    return batchError(
                        i,
                        "Unsupported native vertex shader.");
                }

                if (native.coordinateLayout.vertexShader !=
                    native.shaderSelection.vertexShader)
                {
                    return batchError(
                        i,
                        "Vertex coordinate layout does not "
                        "match the selected shader.",
                        core::ErrorCode::InvalidData);
                }

                if (native.nativeTextureUnit().textureCount != 1 ||
                    native.shaderSelection.textureCount != 1)
                {
                    return batchError(
                        i,
                        "OBJ export requires exactly one "
                        "native texture per render batch.");
                }

                if (native.materialLayer() != 0)
                {
                    return batchError(
                        i,
                        "Nonzero native material layers "
                        "are not supported.");
                }

                const auto blendMode =
                    native.batch.material.blendMode;

                const auto pixelShader =
                    native.shaderSelection.pixelShader;

                switch (blendMode)
                {
                case assets::BlendMode::Opaque:

                    if (pixelShader !=
                        assembly::M2PixelShader::Combiners_Opaque)
                    {
                        return batchError(
                            i,
                            "Unsupported opaque pixel shader.");
                    }

                    break;

                case assets::BlendMode::Masked:

                    if (pixelShader !=
                        assembly::M2PixelShader::Combiners_Mod)
                    {
                        return batchError(
                            i,
                            "Unsupported masked pixel shader.");
                    }

                    break;

                default:

                    return batchError(
                        i,
                        "Unsupported native blend mode.");
                }
            }

            return ValidationResult::success();
        }

    }

    core::Result<void>
        M2ObjModelExporter::validateRepresentable(
            const assembly::ResolvedM2Model& model)
    {
        return validateNativeRendering(model);
    }

    core::Result<ObjModelExportReport>
        M2ObjModelExporter::exportModel(
            const assembly::ResolvedM2Model& model,
            const resources::AssetResourceIndex& index,
            const std::filesystem::path& outputDirectory,
            const ObjModelExportOptions& options)
    {
        // Option errors are reported before native-format errors.
        const auto optionValidation =
            ObjModelExporter::validateOptions(options);

        if (!optionValidation)
        {
            return ExportResult::failure(
                withContext(
                    optionValidation.error(),
                    "option validation"));
        }

        const auto nativeValidation =
            validateNativeRendering(model);

        if (!nativeValidation)
        {
            return ExportResult::failure(
                withContext(
                    nativeValidation.error(),
                    "native rendering validation"));
        }

        return ObjModelExporter::exportModel(
            model.model,
            index,
            outputDirectory,
            options);
    }
}
