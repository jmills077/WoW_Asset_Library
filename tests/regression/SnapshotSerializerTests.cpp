#include "SnapshotSerializer.h"
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include <limits>
#include <stdexcept>
#include <fstream>
#include <iterator>
#include "../fixtures/FilesystemFixture.h"
namespace wow::regression {
namespace {
using Json = nlohmann::ordered_json;
RegressionSnapshot fixture() {
    RegressionSnapshot s{};
    s.assetName = "assetName";
    s.modelRelativePath = "modelRelativePath";
    s.nativeResources.resize(1);
    s.nativeResources[0].relativePath = "relativePath";
    s.nativeResources[0].resourceType = "resourceType";
    s.nativeResources[0].fileDataId = 123u;
    s.nativeResources[0].sizeBytes = 18446744073709551615ULL;
    s.nativeResources[0].checksum = "0123456789abcdef";
    s.geometry.vertexCount = 18446744073709551615ULL;
    s.geometry.indexCount = 18446744073709551615ULL;
    s.geometry.triangleCount = 18446744073709551615ULL;
    s.geometry.boundsMin[0] = 1.125f;
    s.geometry.boundsMin[1] = 2.125f;
    s.geometry.boundsMin[2] = 3.125f;
    s.geometry.boundsMax[0] = 1.125f;
    s.geometry.boundsMax[1] = 2.125f;
    s.geometry.boundsMax[2] = 3.125f;
    s.geometry.positionsChecksum = "0123456789abcdef";
    s.geometry.normalsChecksum = "0123456789abcdef";
    s.geometry.uv0Checksum = "0123456789abcdef";
    s.geometry.uv1Checksum = "0123456789abcdef";
    s.geometry.indicesChecksum = "0123456789abcdef";
    s.geometry.sections.resize(1);
    s.geometry.sections[0].firstIndex = 7;
    s.geometry.sections[0].indexCount = 7;
    s.renderBatches.resize(1);
    s.renderBatches[0].nativeBatchIndex = 18446744073709551615ULL;
    s.renderBatches[0].sectionIndex = 7;
    s.renderBatches[0].priority = -7;
    s.renderBatches[0].materialLayer = 7;
    s.renderBatches[0].material.blendMode = "blendMode";
    s.renderBatches[0].material.twoSided = true;
    s.renderBatches[0].material.unlit = true;
    s.renderBatches[0].material.depthTest = true;
    s.renderBatches[0].material.depthWrite = true;
    s.renderBatches[0].shader.nativeShaderId = 7;
    s.renderBatches[0].shader.textureCount = 7;
    s.renderBatches[0].shader.vertexShader = "vertexShader";
    s.renderBatches[0].shader.pixelShader = "pixelShader";
    s.renderBatches[0].shader.edgeFade = true;
    s.renderBatches[0].shader.vertexCoordinates[0].source = "source";
    s.renderBatches[0].shader.vertexCoordinates[0].transformSlot = "transformSlot";
    s.renderBatches[0].shader.vertexCoordinates[1].source = "source";
    s.renderBatches[0].shader.vertexCoordinates[1].transformSlot = "transformSlot";
    s.renderBatches[0].shader.vertexCoordinates[2].source = "source";
    s.renderBatches[0].shader.vertexCoordinates[2].transformSlot = "transformSlot";
    s.renderBatches[0].shader.pixelCoordinateOutputs[0] = 1;
    s.renderBatches[0].shader.pixelCoordinateOutputs[1] = 2;
    s.renderBatches[0].shader.pixelCoordinateOutputs[2] = 3;
    s.renderBatches[0].shader.pixelCoordinateOutputs[3] = 4;
    s.renderBatches[0].shader.diffuse.textureRgbMask = 7;
    s.renderBatches[0].shader.diffuse.textureAlphaMask = 7;
    s.renderBatches[0].shader.diffuse.textureWeightMask = 7;
    s.renderBatches[0].shader.discardAlpha.textureRgbMask = 7;
    s.renderBatches[0].shader.discardAlpha.textureAlphaMask = 7;
    s.renderBatches[0].shader.discardAlpha.textureWeightMask = 7;
    s.renderBatches[0].shader.specular.textureRgbMask = 7;
    s.renderBatches[0].shader.specular.textureAlphaMask = 7;
    s.renderBatches[0].shader.specular.textureWeightMask = 7;
    s.renderBatches[0].shader.allDependencies.textureRgbMask = 7;
    s.renderBatches[0].shader.allDependencies.textureAlphaMask = 7;
    s.renderBatches[0].shader.allDependencies.textureWeightMask = 7;
    s.renderBatches[0].shader.effectivePreviewDependencies.textureRgbMask = 7;
    s.renderBatches[0].shader.effectivePreviewDependencies.textureAlphaMask = 7;
    s.renderBatches[0].shader.effectivePreviewDependencies.textureWeightMask = 7;
    s.renderBatches[0].shader.canDiscard = true;
    s.renderBatches[0].textureBindings.resize(1);
    s.renderBatches[0].textureBindings[0].slot = 7;
    s.renderBatches[0].textureBindings[0].fileDataId = 123u;
    s.renderBatches[0].textureBindings[0].filename = "filename";
    s.renderBatches[0].textureBindings[0].addressU = "addressU";
    s.renderBatches[0].textureBindings[0].addressV = "addressV";
    s.renderBatches[0].textureBindings[0].coordinates.source = "source";
    s.renderBatches[0].textureBindings[0].coordinates.transformSlot = "transformSlot";
    s.renderBatches[0].textureBindings[0].diffuseUsage.rgb = true;
    s.renderBatches[0].textureBindings[0].diffuseUsage.alpha = true;
    s.renderBatches[0].textureBindings[0].discardAlphaUsage.rgb = true;
    s.renderBatches[0].textureBindings[0].discardAlphaUsage.alpha = true;
    s.renderBatches[0].textureBindings[0].specularUsage.rgb = true;
    s.renderBatches[0].textureBindings[0].specularUsage.alpha = true;
    s.renderBatches[0].textureBindings[0].effectivePreviewUsage.rgb = true;
    s.renderBatches[0].textureBindings[0].effectivePreviewUsage.alpha = true;
    s.renderBatches[0].fullyResolved = true;
    s.renderBatches[0].undeclaredCalculationTextureMask = 7;
    s.renderBatches[0].undeclaredPreviewTextureMask = 7;
    s.textures.resize(1);
    s.textures[0].fileDataId = 123u;
    s.textures[0].relativePath = "relativePath";
    s.textures[0].magic = "magic";
    s.textures[0].contentType = "contentType";
    s.textures[0].encoding = "encoding";
    s.textures[0].alphaDepth = 7;
    s.textures[0].alphaEncoding = 7;
    s.textures[0].hasMipmaps = 7;
    s.textures[0].width = 7;
    s.textures[0].height = 7;
    s.textures[0].mipmaps.resize(1);
    s.textures[0].mipmaps[0].level = 7;
    s.textures[0].mipmaps[0].width = 7;
    s.textures[0].mipmaps[0].height = 7;
    s.textures[0].mipmaps[0].decodedSizeBytes = 18446744073709551615ULL;
    s.textures[0].mipmaps[0].pixelChecksum = "0123456789abcdef";
    s.exports.files.resize(1);
    s.exports.files[0].relativePath = "relativePath";
    s.exports.files[0].fileType = "fileType";
    s.exports.files[0].sizeBytes = 18446744073709551615ULL;
    s.exports.files[0].checksum = "0123456789abcdef";
    s.nativeResources[0].fileDataId.reset();
    s.renderBatches[0].material.depthWrite = false;
    return s;
}
Json document() { return Json::parse(SnapshotSerializer::serialize(fixture())); }
void reject(const Json& j) { EXPECT_THROW((void)SnapshotSerializer::deserialize(j.dump()), std::runtime_error); }
}
TEST(SnapshotSerializerTests, RoundTrip) { auto s=fixture(); EXPECT_EQ(s,SnapshotSerializer::deserialize(SnapshotSerializer::serialize(s))); }
TEST(SnapshotSerializerTests, Deterministic) { auto s=fixture(); auto text=SnapshotSerializer::serialize(s); EXPECT_EQ(text,SnapshotSerializer::serialize(s)); EXPECT_EQ(text,SnapshotSerializer::serialize(SnapshotSerializer::deserialize(text))); EXPECT_EQ(text.back(),'\n'); EXPECT_EQ(text.find('\r'),std::string::npos); EXPECT_EQ(text.find("{\n    \"schemaVersion\": 1"),0u); }
TEST(SnapshotSerializerTests, InvalidSyntax) { EXPECT_THROW((void)SnapshotSerializer::deserialize("{"),std::runtime_error); }
TEST(SnapshotSerializerTests, DuplicateKeys) { auto t=SnapshotSerializer::serialize(fixture()); t.insert(1,"\"schemaVersion\":1,"); EXPECT_THROW((void)SnapshotSerializer::deserialize(t),std::runtime_error); }
TEST(SnapshotSerializerTests, UnsupportedVersion) { auto j=document(); j["schemaVersion"]=2; reject(j); auto s=fixture(); s.schemaVersion=2; EXPECT_THROW((void)SnapshotSerializer::serialize(s),std::runtime_error); }
TEST(SnapshotSerializerTests, UnsupportedAlgorithm) { auto j=document(); j["checksumAlgorithm"]="other"; reject(j); }
TEST(SnapshotSerializerTests, MissingNestedField) { auto j=document(); j["renderBatches"][0]["material"].erase("depthWrite"); reject(j); }
TEST(SnapshotSerializerTests, UnknownNestedField) { auto j=document(); j["textures"][0]["extra"]=1; reject(j); }
TEST(SnapshotSerializerTests, OptionalFieldRequired) { auto j=document(); j["nativeResources"][0].erase("fileDataId"); reject(j); }
TEST(SnapshotSerializerTests, InvalidBoolean) { auto j=document(); j["renderBatches"][0]["fullyResolved"]=1; reject(j); }
TEST(SnapshotSerializerTests, IntegerRange) { auto j=document(); j["textures"][0]["alphaDepth"]=256; reject(j); j["textures"][0]["alphaDepth"]=-1; reject(j); j["textures"][0]["alphaDepth"]=1.0; reject(j); }
TEST(SnapshotSerializerTests, SignedRange) { auto j=document(); j["renderBatches"][0]["priority"]=-129; reject(j); j["renderBatches"][0]["priority"]=128; reject(j); }
TEST(SnapshotSerializerTests, FixedArrayLength) { auto j=document(); j["geometry"]["boundsMin"]=Json::array({1,2}); reject(j); }
TEST(SnapshotSerializerTests, InvalidChecksum) { auto j=document(); j["geometry"]["positionsChecksum"]="ABCDEF0123456789"; reject(j); auto s=fixture(); s.geometry.positionsChecksum="bad"; EXPECT_THROW((void)SnapshotSerializer::serialize(s),std::runtime_error); }
TEST(SnapshotSerializerTests, NonFiniteFloat) { auto s=fixture(); s.geometry.boundsMin[0]=std::numeric_limits<float>::infinity(); EXPECT_THROW((void)SnapshotSerializer::serialize(s),std::runtime_error); }
TEST(SnapshotSerializerTests, FloatRange) { auto j=document(); j["geometry"]["boundsMin"][0]=1e100; reject(j); j["geometry"]["boundsMin"][0]=1e-100; reject(j); }
TEST(SnapshotSerializerTests, FileRoundTrip) { wow::tests::fixtures::TemporaryDirectory dir; ASSERT_FALSE(dir.path().empty()); auto path=dir.path()/"snapshot.json"; auto s=fixture(); SnapshotSerializer::save(s,path); EXPECT_EQ(s,SnapshotSerializer::load(path)); std::ifstream in(path,std::ios::binary); std::string text((std::istreambuf_iterator<char>(in)),{}); EXPECT_EQ(text,SnapshotSerializer::serialize(s)); }
TEST(SnapshotSerializerTests, MissingFile) { wow::tests::fixtures::TemporaryDirectory dir; ASSERT_FALSE(dir.path().empty()); EXPECT_THROW((void)SnapshotSerializer::load(dir.path()/"missing.json"),std::runtime_error); }
TEST(SnapshotSerializerTests, InvalidOutputPath) { wow::tests::fixtures::TemporaryDirectory dir; ASSERT_FALSE(dir.path().empty()); EXPECT_THROW(SnapshotSerializer::save(fixture(),dir.path()/"missing"/"snapshot.json"),std::runtime_error); }
} // namespace wow::regression
