#include "wow/exporters/GltfModelExporter.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <nlohmann/json.hpp>

#include "wow/core/ErrorCode.h"
#include "wow/core/Try.h"
#include "wow/assets/BlendMode.h"
#include "wow/assets/TextureAddressMode.h"
#include "wow/assets/TextureCoordinateSource.h"
#include "wow/formats/png/PngWriter.h"
#include "wow/loaders/TextureLoader.h"

namespace wow::exporters
{
    namespace
    {
        using Json = nlohmann::ordered_json;
        using Path = std::filesystem::path;
        using ExportResult = core::Result<GltfModelExportReport>;

        // glTF constants.
        constexpr int ArrayBuffer = 34962;
        constexpr int ElementArrayBuffer = 34963;
        constexpr int ComponentFloat = 5126;
        constexpr int ComponentUnsignedInt = 5125;
        constexpr int ModeTriangles = 4;
        constexpr int FilterLinear = 9729;
        constexpr int FilterLinearMipmapLinear = 9987;
        constexpr int WrapRepeat = 10497;
        constexpr int WrapClampToEdge = 33071;

        // WoW's alpha-key threshold for masked (alpha-tested) M2 batches.
        constexpr double MaskedAlphaCutoff = 224.0 / 255.0;

        core::Error exportError(
            core::ErrorCode code,
            std::string message)
        {
            return core::Error{
                code,
                "glTF model export: " + std::move(message),
                std::nullopt };
        }

        bool isValidStem(std::string_view stem)
        {
            if (stem.empty() || stem.front() == '-')
            {
                return false;
            }

            return std::all_of(stem.begin(), stem.end(), [](char c)
            {
                return (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') ||
                    c == '_' || c == '-';
            });
        }

        math::Vector3 convert(
            const math::Vector3& value,
            GltfCoordinateSystem system)
        {
            if (system == GltfCoordinateSystem::YUp)
            {
                return { value.x, value.z, -value.y };
            }

            return value;
        }

        math::Vector3 unitNormal(const math::Vector3& n)
        {
            const float length =
                std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);

            // glTF requires unit-length normals. Degenerate source
            // normals fall back to "up" rather than failing the export.
            if (!(length > 1e-6f) || !std::isfinite(length))
            {
                return { 0.0f, 0.0f, 1.0f };
            }

            return { n.x / length, n.y / length, n.z / length };
        }

        // Binary buffer builder; every view starts 4-byte aligned.
        class BufferBuilder
        {
        public:

            template<typename T>
            void append(const T& value)
            {
                const auto offset = m_bytes.size();
                m_bytes.resize(offset + sizeof(T));
                std::memcpy(m_bytes.data() + offset, &value, sizeof(T));
            }

            void align()
            {
                while (m_bytes.size() % 4 != 0)
                {
                    m_bytes.push_back(std::byte{ 0 });
                }
            }

            std::size_t size() const noexcept
            {
                return m_bytes.size();
            }

            const std::vector<std::byte>& bytes() const noexcept
            {
                return m_bytes;
            }

        private:
            std::vector<std::byte> m_bytes;
        };

        int addBufferView(
            Json& gltf,
            std::size_t offset,
            std::size_t length,
            int target)
        {
            gltf["bufferViews"].push_back({
                { "buffer", 0 },
                { "byteOffset", offset },
                { "byteLength", length },
                { "target", target }
                });

            return static_cast<int>(gltf["bufferViews"].size()) - 1;
        }

        int addAccessor(Json& gltf, Json accessor)
        {
            gltf["accessors"].push_back(std::move(accessor));

            return static_cast<int>(gltf["accessors"].size()) - 1;
        }

        int wrapMode(assets::TextureAddressMode mode)
        {
            return mode == assets::TextureAddressMode::Repeat
                ? WrapRepeat
                : WrapClampToEdge;
        }

        // The texture a simple PBR material should show for a batch:
        // the first binding that has a FileDataID, samples a vertex UV
        // set, and contributes diffuse colour (falling back to the first
        // binding with a FileDataID and a UV set).
        const assets::TextureBinding* previewTexture(
            const assets::RenderBatch& batch)
        {
            const assets::TextureBinding* fallback = nullptr;

            for (const auto& binding : batch.textureBindings)
            {
                if (!binding.reference.hasFileDataId() ||
                    !binding.coordinates.usesVertexUV())
                {
                    continue;
                }

                if (binding.diffuseUsage.rgb)
                {
                    return &binding;
                }

                if (fallback == nullptr)
                {
                    fallback = &binding;
                }
            }

            return fallback;
        }

        struct TextureEntry
        {
            int gltfTexture = -1;
            Path outputPath;
        };

        class TextureWriter
        {
        public:

            TextureWriter(
                Json& gltf,
                const resources::AssetResourceIndex& index,
                Path directory)
                : m_gltf(gltf),
                m_index(index),
                m_directory(std::move(directory))
            {
            }

            core::Result<int> textureFor(
                const assets::TextureBinding& binding)
            {
                const auto fileDataId =
                    binding.reference.fileDataId.value();

                const auto samplerKey = std::make_pair(
                    wrapMode(binding.sampler.addressU),
                    wrapMode(binding.sampler.addressV));

                WOW_TRY(const int image, imageFor(fileDataId),
                    "Texture FileDataID " + std::to_string(fileDataId));

                const int sampler = samplerFor(samplerKey);

                const auto key = std::make_pair(image, sampler);

                if (const auto it = m_textures.find(key);
                    it != m_textures.end())
                {
                    return core::Result<int>::success(it->second);
                }

                m_gltf["textures"].push_back({
                    { "sampler", sampler },
                    { "source", image }
                    });

                const int texture =
                    static_cast<int>(m_gltf["textures"].size()) - 1;

                m_textures.emplace(key, texture);

                return core::Result<int>::success(texture);
            }

            const std::vector<Path>& writtenFiles() const noexcept
            {
                return m_written;
            }

        private:

            core::Result<int> imageFor(std::uint32_t fileDataId)
            {
                if (const auto it = m_images.find(fileDataId);
                    it != m_images.end())
                {
                    return core::Result<int>::success(it->second);
                }

                WOW_TRY(const auto source,
                    m_index.resolve(fileDataId),
                    "resource lookup");

                WOW_TRY(const auto loaded,
                    loaders::TextureLoader::loadBlp(source),
                    "texture loading");

                const auto relative =
                    "textures/" + std::to_string(fileDataId) + ".png";

                const auto output = m_directory / "textures" /
                    (std::to_string(fileDataId) + ".png");

                std::error_code error;

                std::filesystem::create_directories(
                    output.parent_path(), error);

                if (error)
                {
                    return core::Failure{ exportError(
                        core::ErrorCode::FileWriteFailed,
                        "Failed to create texture directory: " +
                            error.message()) };
                }

                WOW_TRY_VOID(
                    formats::png::PngWriter::write(loaded.image, output),
                    "PNG writing");

                m_written.push_back(output);

                m_gltf["images"].push_back({
                    { "uri", relative },
                    { "name", std::to_string(fileDataId) }
                    });

                const int image =
                    static_cast<int>(m_gltf["images"].size()) - 1;

                m_images.emplace(fileDataId, image);

                return core::Result<int>::success(image);
            }

            int samplerFor(std::pair<int, int> wrap)
            {
                if (const auto it = m_samplers.find(wrap);
                    it != m_samplers.end())
                {
                    return it->second;
                }

                m_gltf["samplers"].push_back({
                    { "magFilter", FilterLinear },
                    { "minFilter", FilterLinearMipmapLinear },
                    { "wrapS", wrap.first },
                    { "wrapT", wrap.second }
                    });

                const int sampler =
                    static_cast<int>(m_gltf["samplers"].size()) - 1;

                m_samplers.emplace(wrap, sampler);

                return sampler;
            }

            Json& m_gltf;
            const resources::AssetResourceIndex& m_index;
            Path m_directory;

            std::map<std::uint32_t, int> m_images;
            std::map<std::pair<int, int>, int> m_samplers;
            std::map<std::pair<int, int>, int> m_textures;
            std::vector<Path> m_written;
        };

        core::Result<int> addMaterial(
            Json& gltf,
            TextureWriter& textures,
            const assets::RenderBatch& batch,
            std::size_t batchIndex)
        {
            const auto& state = batch.material;

            Json pbr = {
                { "baseColorFactor", { 1.0, 1.0, 1.0, 1.0 } },
                { "metallicFactor", 0.0 },
                { "roughnessFactor", 1.0 }
            };

            if (const auto* binding = previewTexture(batch))
            {
                WOW_TRY(const int texture, textures.textureFor(*binding),
                    "Render batch " + std::to_string(batchIndex));

                pbr["baseColorTexture"] = {
                    { "index", texture },
                    { "texCoord",
                        binding->coordinates.source ==
                            assets::TextureCoordinateSource::UV1
                            ? 1 : 0 }
                };
            }

            Json material = {
                { "name", "batch_" + std::to_string(batchIndex) },
                { "pbrMetallicRoughness", std::move(pbr) }
            };

            switch (state.blendMode)
            {
            case assets::BlendMode::Opaque:
            case assets::BlendMode::Unknown:
                break;

            case assets::BlendMode::Masked:
                material["alphaMode"] = "MASK";
                material["alphaCutoff"] = MaskedAlphaCutoff;
                break;

            default:
                material["alphaMode"] = "BLEND";
                break;
            }

            if (state.twoSided)
            {
                material["doubleSided"] = true;
            }

            if (state.unlit)
            {
                material["extensions"]["KHR_materials_unlit"] =
                    Json::object();

                auto& used = gltf["extensionsUsed"];

                if (std::find(used.begin(), used.end(),
                    "KHR_materials_unlit") == used.end())
                {
                    used.push_back("KHR_materials_unlit");
                }
            }

            gltf["materials"].push_back(std::move(material));

            return core::Result<int>::success(
                static_cast<int>(gltf["materials"].size()) - 1);
        }

        core::Result<void> writeFile(
            const Path& path,
            const void* data,
            std::size_t size)
        {
            std::ofstream output(path, std::ios::binary | std::ios::trunc);

            output.write(
                static_cast<const char*>(data),
                static_cast<std::streamsize>(size));

            if (!output)
            {
                return core::Failure{ exportError(
                    core::ErrorCode::FileWriteFailed,
                    "Failed to write " + path.string()) };
            }

            return core::Result<void>::success();
        }
    }

    core::Result<GltfModelExportReport> GltfModelExporter::exportModel(
        const assets::ModelAsset& model,
        const resources::AssetResourceIndex& index,
        const std::filesystem::path& outputDirectory,
        const GltfModelExportOptions& options)
    {
        if (!isValidStem(options.filenameStem))
        {
            return core::Failure{ exportError(
                core::ErrorCode::InvalidArgument,
                "Invalid filename stem.") };
        }

        if (options.coordinateSystem != GltfCoordinateSystem::Native &&
            options.coordinateSystem != GltfCoordinateSystem::YUp)
        {
            return core::Failure{ exportError(
                core::ErrorCode::InvalidArgument,
                "Unknown coordinate system.") };
        }

        if (outputDirectory.empty())
        {
            return core::Failure{ exportError(
                core::ErrorCode::InvalidArgument,
                "Output directory is empty.") };
        }

        std::error_code fsError;

        std::filesystem::create_directories(outputDirectory, fsError);

        if (fsError)
        {
            return core::Failure{ exportError(
                core::ErrorCode::FileWriteFailed,
                "Failed to create output directory: " +
                    fsError.message()) };
        }

        const auto& mesh = model.mesh();
        const auto vertices = mesh.vertices();
        const auto indices = mesh.indices();
        const auto sections = model.sections();
        const auto batches = model.renderBatches();

        Json gltf = {
            { "asset", {
                { "version", "2.0" },
                { "generator", "WoWAssetLibrary" } } },
            { "scene", 0 },
            { "scenes", Json::array({ { { "nodes", Json::array() } } }) }
        };

        GltfModelExportReport report;

        report.gltfPath = outputDirectory / (options.filenameStem + ".gltf");
        report.binPath = outputDirectory / (options.filenameStem + ".bin");
        report.vertexCount = vertices.size();
        report.indexCount = indices.size();
        report.triangleCount = model.triangleCount();

        BufferBuilder buffer;
        TextureWriter textures(gltf, index, outputDirectory);

        if (!vertices.empty() && !indices.empty())
        {
            // Vertex attributes, one tightly packed view each.
            const auto count = vertices.size();

            float minimum[3] = {
                std::numeric_limits<float>::max(),
                std::numeric_limits<float>::max(),
                std::numeric_limits<float>::max() };

            float maximum[3] = {
                std::numeric_limits<float>::lowest(),
                std::numeric_limits<float>::lowest(),
                std::numeric_limits<float>::lowest() };

            const auto positionOffset = buffer.size();

            for (const auto& vertex : vertices)
            {
                const auto p =
                    convert(vertex.position, options.coordinateSystem);

                const float values[3] = { p.x, p.y, p.z };

                for (int axis = 0; axis < 3; ++axis)
                {
                    minimum[axis] = std::min(minimum[axis], values[axis]);
                    maximum[axis] = std::max(maximum[axis], values[axis]);
                    buffer.append(values[axis]);
                }
            }

            const int positionView = addBufferView(gltf,
                positionOffset, buffer.size() - positionOffset, ArrayBuffer);

            const auto normalOffset = buffer.size();

            for (const auto& vertex : vertices)
            {
                const auto n = unitNormal(
                    convert(vertex.normal, options.coordinateSystem));

                buffer.append(n.x);
                buffer.append(n.y);
                buffer.append(n.z);
            }

            const int normalView = addBufferView(gltf,
                normalOffset, buffer.size() - normalOffset, ArrayBuffer);

            int uvViews[assets::MeshTextureCoordinateCount] = {};

            for (std::size_t set = 0;
                set < assets::MeshTextureCoordinateCount;
                ++set)
            {
                const auto offset = buffer.size();

                // WoW and glTF both put the UV origin at the top-left,
                // so V is written unchanged.
                for (const auto& vertex : vertices)
                {
                    buffer.append(vertex.textureCoordinates[set].x);
                    buffer.append(vertex.textureCoordinates[set].y);
                }

                uvViews[set] = addBufferView(gltf,
                    offset, buffer.size() - offset, ArrayBuffer);
            }

            Json attributes;

            attributes["POSITION"] = addAccessor(gltf, {
                { "bufferView", positionView },
                { "componentType", ComponentFloat },
                { "count", count },
                { "type", "VEC3" },
                { "min", { minimum[0], minimum[1], minimum[2] } },
                { "max", { maximum[0], maximum[1], maximum[2] } } });

            attributes["NORMAL"] = addAccessor(gltf, {
                { "bufferView", normalView },
                { "componentType", ComponentFloat },
                { "count", count },
                { "type", "VEC3" } });

            for (std::size_t set = 0;
                set < assets::MeshTextureCoordinateCount;
                ++set)
            {
                attributes["TEXCOORD_" + std::to_string(set)] =
                    addAccessor(gltf, {
                        { "bufferView", uvViews[set] },
                        { "componentType", ComponentFloat },
                        { "count", count },
                        { "type", "VEC2" } });
            }

            // One index view shared by all primitives.
            const auto indexOffset = buffer.size();

            for (const auto value : indices)
            {
                buffer.append(value);
            }

            const int indexView = addBufferView(gltf,
                indexOffset, buffer.size() - indexOffset,
                ElementArrayBuffer);

            // Material of the first batch drawn on each section.
            std::map<std::size_t, int> batchMaterials;

            Json primitives = Json::array();

            // A model without sections is drawn as a single primitive.
            std::vector<assets::MeshSection> ranges(
                sections.begin(), sections.end());

            if (ranges.empty())
            {
                ranges.push_back({ 0, static_cast<std::uint32_t>(
                    indices.size()) });
            }

            for (std::size_t s = 0; s < ranges.size(); ++s)
            {
                const auto& section = ranges[s];

                if (section.empty() || !section.isWithin(indices.size()))
                {
                    continue;
                }

                Json primitive = {
                    { "attributes", attributes },
                    { "mode", ModeTriangles },
                    { "indices", addAccessor(gltf, {
                        { "bufferView", indexView },
                        { "byteOffset",
                            std::size_t{ section.firstIndex } *
                                sizeof(std::uint32_t) },
                        { "componentType", ComponentUnsignedInt },
                        { "count", section.indexCount },
                        { "type", "SCALAR" } }) }
                };

                for (std::size_t b = 0; b < batches.size(); ++b)
                {
                    if (batches[b].sectionIndex != s)
                    {
                        continue;
                    }

                    auto found = batchMaterials.find(b);

                    if (found == batchMaterials.end())
                    {
                        WOW_TRY(const int material,
                            addMaterial(gltf, textures, batches[b], b),
                            "glTF model export");

                        found = batchMaterials.emplace(b, material).first;
                    }

                    primitive["material"] = found->second;
                    break;
                }

                primitives.push_back(std::move(primitive));
            }

            report.primitiveCount = primitives.size();

            if (!primitives.empty())
            {
                gltf["meshes"].push_back({
                    { "name", model.name() },
                    { "primitives", std::move(primitives) } });

                gltf["nodes"].push_back({
                    { "name", model.name() },
                    { "mesh", 0 } });

                gltf["scenes"][0]["nodes"].push_back(0);
            }

            buffer.align();

            gltf["buffers"].push_back({
                { "uri", options.filenameStem + ".bin" },
                { "byteLength", buffer.size() } });
        }

        report.materialCount =
            gltf.contains("materials") ? gltf["materials"].size() : 0;

        report.texturePaths = textures.writtenFiles();

        if (buffer.size() > 0)
        {
            WOW_TRY_VOID(
                writeFile(report.binPath,
                    buffer.bytes().data(), buffer.size()),
                "glTF model export");
        }
        else
        {
            report.binPath.clear();
        }

        // The .gltf entry point is written last.
        const auto text = gltf.dump(2);

        WOW_TRY_VOID(
            writeFile(report.gltfPath, text.data(), text.size()),
            "glTF model export");

        return ExportResult::success(std::move(report));
    }
}
