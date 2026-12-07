#include "IntegrationPaths.h"
#include "SnapshotCapture.h"
#include "SnapshotComparison.h"
#include "SnapshotSerializer.h"
#include "../fixtures/FilesystemFixture.h"

#include <gtest/gtest.h>
#include <exception>
#include <filesystem>
#include <sstream>
#include <string>

namespace wow::regression
{
    namespace
    {
        namespace fs = std::filesystem;

        void verifyModel(const char* stem, const char* baselineName)
        {
            const fs::path root = config::assetRoot;
            const fs::path model = std::string(stem) + ".m2";
            const fs::path manifest = std::string(stem) + ".manifest.json";
            const fs::path baseline = fs::path(config::baselineRoot) / baselineName;

            ASSERT_TRUE(fs::is_directory(root)) << "Missing asset root: " << root;
            ASSERT_TRUE(fs::is_regular_file(baseline)) << "Missing reference snapshot: " << baseline;
            ASSERT_TRUE(fs::is_regular_file(root / model)) << "Missing M2: " << root / model;
            ASSERT_TRUE(fs::is_regular_file(root / manifest)) << "Missing manifest: " << root / manifest;

            try
            {
                const auto expected = SnapshotSerializer::load(baseline);
                ASSERT_EQ(expected.modelRelativePath, model.generic_string());
                for (const auto& resource : expected.nativeResources)
                {
                    const auto path = root / resource.relativePath;
                    ASSERT_TRUE(fs::is_regular_file(path)) << "Missing native resource: " << path;
                    const auto actual = SnapshotCapture::resource(root, path,
                        resource.resourceType, resource.fileDataId);
                    ASSERT_EQ(actual, resource) << "Input mismatch: " << path;
                }

                wow::tests::fixtures::TemporaryDirectory temporary;
                ASSERT_FALSE(temporary.path().empty()) << "Cannot allocate temporary directory";
                const auto actual = SnapshotCapture::capture(root, model, manifest,
                    temporary.path() / "exports");
                const auto result = SnapshotComparison::compare(expected, actual);
                std::ostringstream diagnostics;
                for (const auto& difference : result.inputDifferences)
                    diagnostics << "Input: " << difference << '\n';
                for (const auto& difference : result.behaviorDifferences)
                    diagnostics << "Behavior: " << difference << '\n';
                for (const auto& difference : result.exportDifferences)
                    diagnostics << "Export: " << difference << '\n';
                EXPECT_TRUE(result.matches()) << diagnostics.str();
            }
            catch (const std::exception& error)
            {
                FAIL() << "Regression capture failed for " << model << ": " << error.what();
            }
        }
    }

    TEST(ModelRegressionTests, DesolaceRock01)
    {
        verifyModel("world/kalimdor/desolace/passivedoodads/rocks/desolacerock01",
            "DesolaceRock01.json");
    }

    TEST(ModelRegressionTests, SwampSorrowCanopyTree02)
    {
        verifyModel("world/azeroth/swamposorrow/passivedoodads/trees/swampsorrowcanopytree02",
            "SwampSorrowCanopyTree02.json");
    }
}
