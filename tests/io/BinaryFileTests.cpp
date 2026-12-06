#include <gtest/gtest.h>

#include <wow/io/BinaryFile.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace wow::io
{
    class BinaryFileTests : public ::testing::Test
    {
    protected:

        std::filesystem::path m_directory;

        void SetUp() override
        {
            const auto timestamp =
                std::chrono::steady_clock::now()
                .time_since_epoch()
                .count();

            m_directory =
                std::filesystem::temp_directory_path()
                / ("wow_asset_tests_"
                    + std::to_string(timestamp));

            ASSERT_TRUE(
                std::filesystem::create_directory(
                    m_directory
                )
            );
        }

        void TearDown() override
        {
            if (!m_directory.empty())
            {
                std::error_code ec;

                std::filesystem::remove_all(
                    m_directory,
                    ec
                );
            }
        }
    };

    TEST_F(BinaryFileTests, LoadsBinaryFile)
    {
        const auto path = m_directory / "test.bin";

        const std::array<std::byte, 4> expected{
            std::byte{0x42},
            std::byte{0x4C},
            std::byte{0x50},
            std::byte{0x32}
        };

        {
            std::ofstream stream(
                path,
                std::ios::binary
            );

            ASSERT_TRUE(stream.is_open());

            stream.write(
                reinterpret_cast<const char*>(
                    expected.data()
                    ),
                expected.size()
            );

            ASSERT_TRUE(stream.good());
        }

        auto result = BinaryFile::load(path);

        ASSERT_TRUE(result);

        const auto& file = result.value();

        EXPECT_EQ(file.size(), expected.size());
        EXPECT_FALSE(file.empty());
        EXPECT_EQ(file.path(), path);

        const auto data = file.data();

        ASSERT_EQ(data.size(), expected.size());

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            EXPECT_EQ(data[i], expected[i]);
        }
    }

    TEST_F(BinaryFileTests, LoadsEmptyFile)
    {
        const auto path = m_directory / "empty.bin";

        {
            std::ofstream stream(
                path,
                std::ios::binary
            );

            ASSERT_TRUE(stream.is_open());
        }

        auto result = BinaryFile::load(path);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
        EXPECT_EQ(result.value().size(), 0u);
        EXPECT_TRUE(result.value().data().empty());
    }

    TEST_F(BinaryFileTests, MissingFileReturnsError)
    {
        const auto path =
            m_directory / "nonexistent.bin";

        auto result = BinaryFile::load(path);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound
        );

        EXPECT_FALSE(
            result.error().offset.has_value()
        );
    }
}