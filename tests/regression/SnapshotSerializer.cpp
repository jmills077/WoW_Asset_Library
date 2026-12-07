#include "SnapshotSerializer.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <initializer_list>
#include <cstddef>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <type_traits>

namespace wow::regression {
    namespace {
        using Json = nlohmann::ordered_json;
        using Context = std::string;
        [[noreturn]] void fail(const Context& p, const std::string& m) {
            throw std::runtime_error(p + ": " + m);
        }
        void object(const Json& j, std::initializer_list<const char*> fields, const Context& p) {
            if (!j.is_object()) fail(p, "Expected object");
            for (auto f : fields) if (!j.contains(f)) fail(p + "." + f, "Missing required field");
            for (auto it = j.begin(); it != j.end(); ++it) {
                bool found = false;
                for (auto f : fields) if (it.key() == f) found = true;
                if (!found) fail(p + "." + it.key(), "Unknown field");
            }
        }
        template<class T> T integer(const Json& j, const Context& p) {
            if (j.is_number_unsigned()) {
                auto n = j.get<std::uint64_t>();
                if (n > static_cast<std::uint64_t>(std::numeric_limits<T>::max())) fail(p, "Integer out of range");
                return static_cast<T>(n);
            }
            if (!j.is_number_integer()) fail(p, "Expected integer");
            auto n = j.get<std::int64_t>();
            if constexpr (std::is_signed_v<T>) {
                if (n < std::numeric_limits<T>::min() || n > std::numeric_limits<T>::max()) fail(p, "Integer out of range");
            }
            else {
                if (n < 0 || static_cast<std::uint64_t>(n) > std::numeric_limits<T>::max()) fail(p, "Integer out of range");
            }
            return static_cast<T>(n);
        }
        std::string str(const Json& j, const Context& p) {
            if (!j.is_string()) fail(p, "Expected string");
            return j.get<std::string>();
        }
        bool boolean(const Json& j, const Context& p) {
            if (!j.is_boolean()) fail(p, "Expected boolean");
            return j.get<bool>();
        }
        void checksum(const std::string& s, const Context& p) {
            if (s.size() != 16 || s.find_first_not_of("0123456789abcdef") != std::string::npos) fail(p, "Expected 16 lowercase hexadecimal characters");
        }
        std::string readHash(const Json& j, const Context& p) { auto s = str(j, p); checksum(s, p); return s; }
        Json writeHash(const std::string& s, const Context& p) { checksum(s, p); return s; }
        float real(const Json& j, const Context& p) {
            if (!j.is_number()) fail(p, "Expected number");
            auto n = j.get<double>();
            if (!std::isfinite(n) || std::abs(n) > std::numeric_limits<float>::max()) fail(p, "Float out of range");
            auto f = static_cast<float>(n);
            if (n != 0 && f == 0) fail(p, "Float underflow");
            return f;
        }
        Json writeReal(float f, const Context& p) { if (!std::isfinite(f)) fail(p, "Non-finite float"); return static_cast<double>(f); }
        std::optional<std::uint32_t> optionalId(const Json& j, const Context& p) { if (j.is_null()) return std::nullopt; return integer<std::uint32_t>(j, p); }
        Json writeId(const std::optional<std::uint32_t>& v) { return v ? Json(*v) : Json(nullptr); }
        template<class C, class F> Json collection(const C& c, const Context& p, F f) {
            Json j = Json::array(); std::size_t i = 0;
            for (const auto& v : c) j.push_back(f(v, p + "[" + std::to_string(i++) + "]"));
            return j;
        }
        template<class T, class F> std::vector<T> vectorOf(const Json& j, const Context& p, F f) {
            if (!j.is_array()) fail(p, "Expected array");
            std::vector<T> v; v.reserve(j.size());
            for (std::size_t i = 0; i < j.size(); ++i) v.push_back(f(j.at(i), p + "[" + std::to_string(i) + "]"));
            return v;
        }
        template<class T, std::size_t N, class F> std::array<T, N> arrayOf(const Json& j, const Context& p, F f) {
            if (!j.is_array() || j.size() != N) fail(p, "Incorrect fixed array length");
            std::array<T, N> v{};
            for (std::size_t i = 0; i < N; ++i) v[i] = f(j.at(i), p + "[" + std::to_string(i) + "]");
            return v;
        }
        void version(const RegressionSnapshot& s) {
            if (s.schemaVersion != RegressionSnapshot::kSchemaVersion) fail("snapshot.schemaVersion", "Unsupported schema version");
            if (s.checksumAlgorithm != "fnv1a64") fail("snapshot.checksumAlgorithm", "Unsupported checksum algorithm");
        }

        Json writeNativeResourceSnapshot(const NativeResourceSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["relativePath"] = Json(v.relativePath);
            j["resourceType"] = Json(v.resourceType);
            j["fileDataId"] = writeId(v.fileDataId);
            j["sizeBytes"] = Json(v.sizeBytes);
            j["checksum"] = writeHash(v.checksum, p + ".checksum");
            return j;
        }
        NativeResourceSnapshot readNativeResourceSnapshot(const Json& j, const Context& p) {
            object(j, { "relativePath", "resourceType", "fileDataId", "sizeBytes", "checksum" }, p);
            NativeResourceSnapshot v{};
            v.relativePath = str(j.at("relativePath"), p + ".relativePath");
            v.resourceType = str(j.at("resourceType"), p + ".resourceType");
            v.fileDataId = optionalId(j.at("fileDataId"), p + ".fileDataId");
            v.sizeBytes = integer<std::uint64_t>(j.at("sizeBytes"), p + ".sizeBytes");
            v.checksum = readHash(j.at("checksum"), p + ".checksum");
            return v;
        }

        Json writeMeshSectionSnapshot(const MeshSectionSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["firstIndex"] = Json(v.firstIndex);
            j["indexCount"] = Json(v.indexCount);
            return j;
        }
        MeshSectionSnapshot readMeshSectionSnapshot(const Json& j, const Context& p) {
            object(j, { "firstIndex", "indexCount" }, p);
            MeshSectionSnapshot v{};
            v.firstIndex = integer<std::uint32_t>(j.at("firstIndex"), p + ".firstIndex");
            v.indexCount = integer<std::uint32_t>(j.at("indexCount"), p + ".indexCount");
            return v;
        }

        Json writeGeometrySnapshot(const GeometrySnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["vertexCount"] = Json(v.vertexCount);
            j["indexCount"] = Json(v.indexCount);
            j["triangleCount"] = Json(v.triangleCount);
            j["boundsMin"] = collection(v.boundsMin, p + ".boundsMin", [](const auto& e, [[maybe_unused]] const Context& q) { return writeReal(e, q); });
            j["boundsMax"] = collection(v.boundsMax, p + ".boundsMax", [](const auto& e, [[maybe_unused]] const Context& q) { return writeReal(e, q); });
            j["positionsChecksum"] = writeHash(v.positionsChecksum, p + ".positionsChecksum");
            j["normalsChecksum"] = writeHash(v.normalsChecksum, p + ".normalsChecksum");
            j["uv0Checksum"] = writeHash(v.uv0Checksum, p + ".uv0Checksum");
            j["uv1Checksum"] = writeHash(v.uv1Checksum, p + ".uv1Checksum");
            j["indicesChecksum"] = writeHash(v.indicesChecksum, p + ".indicesChecksum");
            j["sections"] = collection(v.sections, p + ".sections", [](const auto& e, [[maybe_unused]] const Context& q) { return writeMeshSectionSnapshot(e, q); });
            return j;
        }
        GeometrySnapshot readGeometrySnapshot(const Json& j, const Context& p) {
            object(j, { "vertexCount", "indexCount", "triangleCount", "boundsMin", "boundsMax", "positionsChecksum", "normalsChecksum", "uv0Checksum", "uv1Checksum", "indicesChecksum", "sections" }, p);
            GeometrySnapshot v{};
            v.vertexCount = integer<std::uint64_t>(j.at("vertexCount"), p + ".vertexCount");
            v.indexCount = integer<std::uint64_t>(j.at("indexCount"), p + ".indexCount");
            v.triangleCount = integer<std::uint64_t>(j.at("triangleCount"), p + ".triangleCount");
            v.boundsMin = arrayOf<float, 3>(j.at("boundsMin"), p + ".boundsMin", [](const Json& e, const Context& q) { return real(e, q); });
            v.boundsMax = arrayOf<float, 3>(j.at("boundsMax"), p + ".boundsMax", [](const Json& e, const Context& q) { return real(e, q); });
            v.positionsChecksum = readHash(j.at("positionsChecksum"), p + ".positionsChecksum");
            v.normalsChecksum = readHash(j.at("normalsChecksum"), p + ".normalsChecksum");
            v.uv0Checksum = readHash(j.at("uv0Checksum"), p + ".uv0Checksum");
            v.uv1Checksum = readHash(j.at("uv1Checksum"), p + ".uv1Checksum");
            v.indicesChecksum = readHash(j.at("indicesChecksum"), p + ".indicesChecksum");
            v.sections = vectorOf<MeshSectionSnapshot>(j.at("sections"), p + ".sections", [](const Json& e, const Context& q) { return readMeshSectionSnapshot(e, q); });
            return v;
        }

        Json writeMaterialStateSnapshot(const MaterialStateSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["blendMode"] = Json(v.blendMode);
            j["twoSided"] = Json(v.twoSided);
            j["unlit"] = Json(v.unlit);
            j["depthTest"] = Json(v.depthTest);
            j["depthWrite"] = Json(v.depthWrite);
            return j;
        }
        MaterialStateSnapshot readMaterialStateSnapshot(const Json& j, const Context& p) {
            object(j, { "blendMode", "twoSided", "unlit", "depthTest", "depthWrite" }, p);
            MaterialStateSnapshot v{};
            v.blendMode = str(j.at("blendMode"), p + ".blendMode");
            v.twoSided = boolean(j.at("twoSided"), p + ".twoSided");
            v.unlit = boolean(j.at("unlit"), p + ".unlit");
            v.depthTest = boolean(j.at("depthTest"), p + ".depthTest");
            v.depthWrite = boolean(j.at("depthWrite"), p + ".depthWrite");
            return v;
        }

        Json writeTextureCoordinateSnapshot(const TextureCoordinateSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["source"] = Json(v.source);
            j["transformSlot"] = Json(v.transformSlot);
            return j;
        }
        TextureCoordinateSnapshot readTextureCoordinateSnapshot(const Json& j, const Context& p) {
            object(j, { "source", "transformSlot" }, p);
            TextureCoordinateSnapshot v{};
            v.source = str(j.at("source"), p + ".source");
            v.transformSlot = str(j.at("transformSlot"), p + ".transformSlot");
            return v;
        }

        Json writeTextureChannelUsageSnapshot(const TextureChannelUsageSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["rgb"] = Json(v.rgb);
            j["alpha"] = Json(v.alpha);
            return j;
        }
        TextureChannelUsageSnapshot readTextureChannelUsageSnapshot(const Json& j, const Context& p) {
            object(j, { "rgb", "alpha" }, p);
            TextureChannelUsageSnapshot v{};
            v.rgb = boolean(j.at("rgb"), p + ".rgb");
            v.alpha = boolean(j.at("alpha"), p + ".alpha");
            return v;
        }

        Json writeTextureBindingSnapshot(const TextureBindingSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["slot"] = Json(v.slot);
            j["fileDataId"] = writeId(v.fileDataId);
            j["filename"] = Json(v.filename);
            j["addressU"] = Json(v.addressU);
            j["addressV"] = Json(v.addressV);
            j["coordinates"] = writeTextureCoordinateSnapshot(v.coordinates, p + ".coordinates");
            j["diffuseUsage"] = writeTextureChannelUsageSnapshot(v.diffuseUsage, p + ".diffuseUsage");
            j["discardAlphaUsage"] = writeTextureChannelUsageSnapshot(v.discardAlphaUsage, p + ".discardAlphaUsage");
            j["specularUsage"] = writeTextureChannelUsageSnapshot(v.specularUsage, p + ".specularUsage");
            j["effectivePreviewUsage"] = writeTextureChannelUsageSnapshot(v.effectivePreviewUsage, p + ".effectivePreviewUsage");
            return j;
        }
        TextureBindingSnapshot readTextureBindingSnapshot(const Json& j, const Context& p) {
            object(j, { "slot", "fileDataId", "filename", "addressU", "addressV", "coordinates", "diffuseUsage", "discardAlphaUsage", "specularUsage", "effectivePreviewUsage" }, p);
            TextureBindingSnapshot v{};
            v.slot = integer<std::uint32_t>(j.at("slot"), p + ".slot");
            v.fileDataId = optionalId(j.at("fileDataId"), p + ".fileDataId");
            v.filename = str(j.at("filename"), p + ".filename");
            v.addressU = str(j.at("addressU"), p + ".addressU");
            v.addressV = str(j.at("addressV"), p + ".addressV");
            v.coordinates = readTextureCoordinateSnapshot(j.at("coordinates"), p + ".coordinates");
            v.diffuseUsage = readTextureChannelUsageSnapshot(j.at("diffuseUsage"), p + ".diffuseUsage");
            v.discardAlphaUsage = readTextureChannelUsageSnapshot(j.at("discardAlphaUsage"), p + ".discardAlphaUsage");
            v.specularUsage = readTextureChannelUsageSnapshot(j.at("specularUsage"), p + ".specularUsage");
            v.effectivePreviewUsage = readTextureChannelUsageSnapshot(j.at("effectivePreviewUsage"), p + ".effectivePreviewUsage");
            return v;
        }

        Json writeShaderDependenciesSnapshot(const ShaderDependenciesSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["textureRgbMask"] = Json(v.textureRgbMask);
            j["textureAlphaMask"] = Json(v.textureAlphaMask);
            j["textureWeightMask"] = Json(v.textureWeightMask);
            return j;
        }
        ShaderDependenciesSnapshot readShaderDependenciesSnapshot(const Json& j, const Context& p) {
            object(j, { "textureRgbMask", "textureAlphaMask", "textureWeightMask" }, p);
            ShaderDependenciesSnapshot v{};
            v.textureRgbMask = integer<std::uint8_t>(j.at("textureRgbMask"), p + ".textureRgbMask");
            v.textureAlphaMask = integer<std::uint8_t>(j.at("textureAlphaMask"), p + ".textureAlphaMask");
            v.textureWeightMask = integer<std::uint8_t>(j.at("textureWeightMask"), p + ".textureWeightMask");
            return v;
        }

        Json writeShaderSnapshot(const ShaderSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["nativeShaderId"] = Json(v.nativeShaderId);
            j["textureCount"] = Json(v.textureCount);
            j["vertexShader"] = Json(v.vertexShader);
            j["pixelShader"] = Json(v.pixelShader);
            j["edgeFade"] = Json(v.edgeFade);
            j["vertexCoordinates"] = collection(v.vertexCoordinates, p + ".vertexCoordinates", [](const auto& e, [[maybe_unused]] const Context& q) { return writeTextureCoordinateSnapshot(e, q); });
            j["pixelCoordinateOutputs"] = collection(v.pixelCoordinateOutputs, p + ".pixelCoordinateOutputs", [](const auto& e, [[maybe_unused]] const Context& q) { return Json(e); });
            j["diffuse"] = writeShaderDependenciesSnapshot(v.diffuse, p + ".diffuse");
            j["discardAlpha"] = writeShaderDependenciesSnapshot(v.discardAlpha, p + ".discardAlpha");
            j["specular"] = writeShaderDependenciesSnapshot(v.specular, p + ".specular");
            j["allDependencies"] = writeShaderDependenciesSnapshot(v.allDependencies, p + ".allDependencies");
            j["effectivePreviewDependencies"] = writeShaderDependenciesSnapshot(v.effectivePreviewDependencies, p + ".effectivePreviewDependencies");
            j["canDiscard"] = Json(v.canDiscard);
            return j;
        }
        ShaderSnapshot readShaderSnapshot(const Json& j, const Context& p) {
            object(j, { "nativeShaderId", "textureCount", "vertexShader", "pixelShader", "edgeFade", "vertexCoordinates", "pixelCoordinateOutputs", "diffuse", "discardAlpha", "specular", "allDependencies", "effectivePreviewDependencies", "canDiscard" }, p);
            ShaderSnapshot v{};
            v.nativeShaderId = integer<std::uint16_t>(j.at("nativeShaderId"), p + ".nativeShaderId");
            v.textureCount = integer<std::uint16_t>(j.at("textureCount"), p + ".textureCount");
            v.vertexShader = str(j.at("vertexShader"), p + ".vertexShader");
            v.pixelShader = str(j.at("pixelShader"), p + ".pixelShader");
            v.edgeFade = boolean(j.at("edgeFade"), p + ".edgeFade");
            v.vertexCoordinates = arrayOf<TextureCoordinateSnapshot, 3>(j.at("vertexCoordinates"), p + ".vertexCoordinates", [](const Json& e, const Context& q) { return readTextureCoordinateSnapshot(e, q); });
            v.pixelCoordinateOutputs = arrayOf<std::uint8_t, 4>(j.at("pixelCoordinateOutputs"), p + ".pixelCoordinateOutputs", [](const Json& e, const Context& q) { return integer<std::uint8_t>(e, q); });
            v.diffuse = readShaderDependenciesSnapshot(j.at("diffuse"), p + ".diffuse");
            v.discardAlpha = readShaderDependenciesSnapshot(j.at("discardAlpha"), p + ".discardAlpha");
            v.specular = readShaderDependenciesSnapshot(j.at("specular"), p + ".specular");
            v.allDependencies = readShaderDependenciesSnapshot(j.at("allDependencies"), p + ".allDependencies");
            v.effectivePreviewDependencies = readShaderDependenciesSnapshot(j.at("effectivePreviewDependencies"), p + ".effectivePreviewDependencies");
            v.canDiscard = boolean(j.at("canDiscard"), p + ".canDiscard");
            return v;
        }

        Json writeRenderBatchSnapshot(const RenderBatchSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["nativeBatchIndex"] = Json(v.nativeBatchIndex);
            j["sectionIndex"] = Json(v.sectionIndex);
            j["priority"] = Json(v.priority);
            j["materialLayer"] = Json(v.materialLayer);
            j["material"] = writeMaterialStateSnapshot(v.material, p + ".material");
            j["shader"] = writeShaderSnapshot(v.shader, p + ".shader");
            j["textureBindings"] = collection(v.textureBindings, p + ".textureBindings", [](const auto& e, [[maybe_unused]] const Context& q) { return writeTextureBindingSnapshot(e, q); });
            j["fullyResolved"] = Json(v.fullyResolved);
            j["undeclaredCalculationTextureMask"] = Json(v.undeclaredCalculationTextureMask);
            j["undeclaredPreviewTextureMask"] = Json(v.undeclaredPreviewTextureMask);
            return j;
        }
        RenderBatchSnapshot readRenderBatchSnapshot(const Json& j, const Context& p) {
            object(j, { "nativeBatchIndex", "sectionIndex", "priority", "materialLayer", "material", "shader", "textureBindings", "fullyResolved", "undeclaredCalculationTextureMask", "undeclaredPreviewTextureMask" }, p);
            RenderBatchSnapshot v{};
            v.nativeBatchIndex = integer<std::uint64_t>(j.at("nativeBatchIndex"), p + ".nativeBatchIndex");
            v.sectionIndex = integer<std::uint32_t>(j.at("sectionIndex"), p + ".sectionIndex");
            v.priority = integer<std::int8_t>(j.at("priority"), p + ".priority");
            v.materialLayer = integer<std::uint16_t>(j.at("materialLayer"), p + ".materialLayer");
            v.material = readMaterialStateSnapshot(j.at("material"), p + ".material");
            v.shader = readShaderSnapshot(j.at("shader"), p + ".shader");
            v.textureBindings = vectorOf<TextureBindingSnapshot>(j.at("textureBindings"), p + ".textureBindings", [](const Json& e, const Context& q) { return readTextureBindingSnapshot(e, q); });
            v.fullyResolved = boolean(j.at("fullyResolved"), p + ".fullyResolved");
            v.undeclaredCalculationTextureMask = integer<std::uint8_t>(j.at("undeclaredCalculationTextureMask"), p + ".undeclaredCalculationTextureMask");
            v.undeclaredPreviewTextureMask = integer<std::uint8_t>(j.at("undeclaredPreviewTextureMask"), p + ".undeclaredPreviewTextureMask");
            return v;
        }

        Json writeMipmapSnapshot(const MipmapSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["level"] = Json(v.level);
            j["width"] = Json(v.width);
            j["height"] = Json(v.height);
            j["decodedSizeBytes"] = Json(v.decodedSizeBytes);
            j["pixelChecksum"] = writeHash(v.pixelChecksum, p + ".pixelChecksum");
            return j;
        }
        MipmapSnapshot readMipmapSnapshot(const Json& j, const Context& p) {
            object(j, { "level", "width", "height", "decodedSizeBytes", "pixelChecksum" }, p);
            MipmapSnapshot v{};
            v.level = integer<std::uint32_t>(j.at("level"), p + ".level");
            v.width = integer<std::uint32_t>(j.at("width"), p + ".width");
            v.height = integer<std::uint32_t>(j.at("height"), p + ".height");
            v.decodedSizeBytes = integer<std::uint64_t>(j.at("decodedSizeBytes"), p + ".decodedSizeBytes");
            v.pixelChecksum = readHash(j.at("pixelChecksum"), p + ".pixelChecksum");
            return v;
        }

        Json writeTextureSnapshot(const TextureSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["fileDataId"] = writeId(v.fileDataId);
            j["relativePath"] = Json(v.relativePath);
            j["magic"] = Json(v.magic);
            j["contentType"] = Json(v.contentType);
            j["encoding"] = Json(v.encoding);
            j["alphaDepth"] = Json(v.alphaDepth);
            j["alphaEncoding"] = Json(v.alphaEncoding);
            j["hasMipmaps"] = Json(v.hasMipmaps);
            j["width"] = Json(v.width);
            j["height"] = Json(v.height);
            j["mipmaps"] = collection(v.mipmaps, p + ".mipmaps", [](const auto& e, [[maybe_unused]] const Context& q) { return writeMipmapSnapshot(e, q); });
            return j;
        }
        TextureSnapshot readTextureSnapshot(const Json& j, const Context& p) {
            object(j, { "fileDataId", "relativePath", "magic", "contentType", "encoding", "alphaDepth", "alphaEncoding", "hasMipmaps", "width", "height", "mipmaps" }, p);
            TextureSnapshot v{};
            v.fileDataId = optionalId(j.at("fileDataId"), p + ".fileDataId");
            v.relativePath = str(j.at("relativePath"), p + ".relativePath");
            v.magic = str(j.at("magic"), p + ".magic");
            v.contentType = str(j.at("contentType"), p + ".contentType");
            v.encoding = str(j.at("encoding"), p + ".encoding");
            v.alphaDepth = integer<std::uint8_t>(j.at("alphaDepth"), p + ".alphaDepth");
            v.alphaEncoding = integer<std::uint8_t>(j.at("alphaEncoding"), p + ".alphaEncoding");
            v.hasMipmaps = integer<std::uint8_t>(j.at("hasMipmaps"), p + ".hasMipmaps");
            v.width = integer<std::uint32_t>(j.at("width"), p + ".width");
            v.height = integer<std::uint32_t>(j.at("height"), p + ".height");
            v.mipmaps = vectorOf<MipmapSnapshot>(j.at("mipmaps"), p + ".mipmaps", [](const Json& e, const Context& q) { return readMipmapSnapshot(e, q); });
            return v;
        }

        Json writeExportedFileSnapshot(const ExportedFileSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["relativePath"] = Json(v.relativePath);
            j["fileType"] = Json(v.fileType);
            j["sizeBytes"] = Json(v.sizeBytes);
            j["checksum"] = writeHash(v.checksum, p + ".checksum");
            return j;
        }
        ExportedFileSnapshot readExportedFileSnapshot(const Json& j, const Context& p) {
            object(j, { "relativePath", "fileType", "sizeBytes", "checksum" }, p);
            ExportedFileSnapshot v{};
            v.relativePath = str(j.at("relativePath"), p + ".relativePath");
            v.fileType = str(j.at("fileType"), p + ".fileType");
            v.sizeBytes = integer<std::uint64_t>(j.at("sizeBytes"), p + ".sizeBytes");
            v.checksum = readHash(j.at("checksum"), p + ".checksum");
            return v;
        }

        Json writeExportSnapshot(const ExportSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            j["files"] = collection(v.files, p + ".files", [](const auto& e, [[maybe_unused]] const Context& q) { return writeExportedFileSnapshot(e, q); });
            return j;
        }
        ExportSnapshot readExportSnapshot(const Json& j, const Context& p) {
            object(j, { "files" }, p);
            ExportSnapshot v{};
            v.files = vectorOf<ExportedFileSnapshot>(j.at("files"), p + ".files", [](const Json& e, const Context& q) { return readExportedFileSnapshot(e, q); });
            return v;
        }

        Json writeRegressionSnapshot(const RegressionSnapshot& v, [[maybe_unused]] const Context& p) {
            Json j = Json::object();
            version(v);
            j["schemaVersion"] = Json(v.schemaVersion);
            j["checksumAlgorithm"] = Json(v.checksumAlgorithm);
            j["assetName"] = Json(v.assetName);
            j["modelRelativePath"] = Json(v.modelRelativePath);
            j["nativeResources"] = collection(v.nativeResources, p + ".nativeResources", [](const auto& e, [[maybe_unused]] const Context& q) { return writeNativeResourceSnapshot(e, q); });
            j["geometry"] = writeGeometrySnapshot(v.geometry, p + ".geometry");
            j["renderBatches"] = collection(v.renderBatches, p + ".renderBatches", [](const auto& e, [[maybe_unused]] const Context& q) { return writeRenderBatchSnapshot(e, q); });
            j["textures"] = collection(v.textures, p + ".textures", [](const auto& e, [[maybe_unused]] const Context& q) { return writeTextureSnapshot(e, q); });
            j["exports"] = writeExportSnapshot(v.exports, p + ".exports");
            return j;
        }
        RegressionSnapshot readRegressionSnapshot(const Json& j, const Context& p) {
            object(j, { "schemaVersion", "checksumAlgorithm", "assetName", "modelRelativePath", "nativeResources", "geometry", "renderBatches", "textures", "exports" }, p);
            RegressionSnapshot v{};
            v.schemaVersion = integer<std::uint32_t>(j.at("schemaVersion"), p + ".schemaVersion");
            v.checksumAlgorithm = str(j.at("checksumAlgorithm"), p + ".checksumAlgorithm");
            version(v);
            v.assetName = str(j.at("assetName"), p + ".assetName");
            v.modelRelativePath = str(j.at("modelRelativePath"), p + ".modelRelativePath");
            v.nativeResources = vectorOf<NativeResourceSnapshot>(j.at("nativeResources"), p + ".nativeResources", [](const Json& e, const Context& q) { return readNativeResourceSnapshot(e, q); });
            v.geometry = readGeometrySnapshot(j.at("geometry"), p + ".geometry");
            v.renderBatches = vectorOf<RenderBatchSnapshot>(j.at("renderBatches"), p + ".renderBatches", [](const Json& e, const Context& q) { return readRenderBatchSnapshot(e, q); });
            v.textures = vectorOf<TextureSnapshot>(j.at("textures"), p + ".textures", [](const Json& e, const Context& q) { return readTextureSnapshot(e, q); });
            v.exports = readExportSnapshot(j.at("exports"), p + ".exports");
            return v;
        }
    } // namespace

    std::string SnapshotSerializer::serialize(const RegressionSnapshot& snapshot) {
        try { return writeRegressionSnapshot(snapshot, "snapshot").dump(4) + "\n"; }
        catch (const Json::exception& e) { fail("snapshot", e.what()); }
    }
    RegressionSnapshot SnapshotSerializer::deserialize(std::string_view text) {
        try {
            std::vector<std::set<std::string>> keys;
            auto callback = [&](int, Json::parse_event_t event, Json& value) {
                if (event == Json::parse_event_t::object_start) keys.emplace_back();
                else if (event == Json::parse_event_t::key) {
                    auto key = value.get<std::string>();
                    if (!keys.back().insert(key).second) fail("snapshot", "Duplicate key: " + key);
                }
                else if (event == Json::parse_event_t::object_end) keys.pop_back();
                return true;
                };
            return readRegressionSnapshot(Json::parse(text.begin(), text.end(), callback), "snapshot");
        }
        catch (const Json::exception& e) { fail("snapshot", e.what()); }
    }
    void SnapshotSerializer::save(const RegressionSnapshot& snapshot, const std::filesystem::path& path) {
        auto text = serialize(snapshot);
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out) fail(path.string(), "Cannot open snapshot for writing");
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.close();
        if (!out) fail(path.string(), "Cannot write snapshot");
    }
    RegressionSnapshot SnapshotSerializer::load(const std::filesystem::path& path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) fail(path.string(), "Cannot open snapshot for reading");
        std::string text;
        char buffer[4096];
        while (in.read(buffer, sizeof buffer)) text.append(buffer, sizeof buffer);
        text.append(buffer, static_cast<std::size_t>(in.gcount()));
        if (in.bad() || !in.eof()) fail(path.string(), "Cannot read snapshot");
        try { return deserialize(text); }
        catch (const std::runtime_error& e) { fail(path.string(), e.what()); }
    }
} // namespace wow::regression
