#include "SnapshotComparison.h"
#include <gtest/gtest.h>
namespace wow::regression {
namespace {
RegressionSnapshot fixture() {
    RegressionSnapshot s;
    s.assetName = "test";
    s.geometry.positionsChecksum = s.geometry.normalsChecksum = s.geometry.uv0Checksum = s.geometry.uv1Checksum = s.geometry.indicesChecksum = "cbf29ce484222325";
    s.nativeResources.push_back({"model.m2", "M2", 1, 10, "cbf29ce484222325"});
    s.exports.files.push_back({"model.obj", "obj", 10, "cbf29ce484222325"});
    return s;
}
TEST(SnapshotComparisonTests, Identical) { auto s = fixture(); EXPECT_TRUE(SnapshotComparison::compare(s,s).matches()); }
TEST(SnapshotComparisonTests, InputMismatchSuppressesBehavior) { auto a=fixture(), b=a; b.nativeResources[0].sizeBytes++; b.geometry.vertexCount++; auto r=SnapshotComparison::compare(a,b); ASSERT_EQ(r.inputDifferences.size(),1u); EXPECT_TRUE(r.behaviorDifferences.empty()); EXPECT_FALSE(r.matches()); }
TEST(SnapshotComparisonTests, GeometryFieldPath) { auto a=fixture(), b=a; b.geometry.boundsMin[1]=2; auto r=SnapshotComparison::compare(a,b); ASSERT_EQ(r.behaviorDifferences.size(),1u); EXPECT_NE(r.behaviorDifferences[0].find("geometry.boundsMin[1]"),std::string::npos); }
TEST(SnapshotComparisonTests, ExportMismatch) { auto a=fixture(), b=a; b.exports.files[0].sizeBytes++; auto r=SnapshotComparison::compare(a,b); EXPECT_TRUE(r.behaviorDifferences.empty()); EXPECT_EQ(r.exportDifferences.size(),1u); EXPECT_FALSE(r.matches()); }
TEST(SnapshotComparisonTests, CollectionSizeMismatch) { auto a=fixture(), b=a; b.exports.files.clear(); auto r=SnapshotComparison::compare(a,b); EXPECT_EQ(r.exportDifferences.size(),1u); }
}
}
