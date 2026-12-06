#include <gtest/gtest.h>

#include <wow/core/Result.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace wow::core
{
    TEST(ResultTests, SuccessfulResultContainsValue)
    {
        auto result =
            Result<std::uint32_t>::success(1024);

        ASSERT_TRUE(result);
        EXPECT_TRUE(result.hasValue());
        EXPECT_EQ(result.value(), 1024u);
    }

    TEST(ResultTests, FailedResultContainsError)
    {
        auto result =
            Result<std::uint32_t>::failure(
                Error{
                    ErrorCode::OutOfBounds,
                    "Invalid read.",
                    128
                }
            );

        ASSERT_FALSE(result);
        EXPECT_FALSE(result.hasValue());

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds
        );

        EXPECT_EQ(
            result.error().message,
            "Invalid read."
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 128u);
    }

    TEST(ResultTests, ErrorOffsetCanBeAbsent)
    {
        auto result = Result<int>::failure(
            Error{
                ErrorCode::FileNotFound,
                "File not found.",
                std::nullopt
            }
        );

        ASSERT_FALSE(result);
        EXPECT_FALSE(result.error().offset.has_value());
    }

    TEST(ResultTests, ValueCanBeModified)
    {
        auto result = Result<int>::success(10);

        ASSERT_TRUE(result);

        result.value() = 20;

        EXPECT_EQ(result.value(), 20);
    }

    TEST(ResultTests, SupportsMoveOnlyValues)
    {
        auto result =
            Result<std::unique_ptr<int>>::success(
                std::make_unique<int>(42)
            );

        ASSERT_TRUE(result);

        auto value = std::move(result).value();

        ASSERT_NE(value, nullptr);
        EXPECT_EQ(*value, 42);
    }

    TEST(ResultTests, VoidResultCanSucceed)
    {
        auto result = Result<void>::success();

        EXPECT_TRUE(result);
        EXPECT_TRUE(result.hasValue());
    }

    TEST(ResultTests, VoidResultCanFail)
    {
        auto result = Result<void>::failure(
            Error{
                ErrorCode::InvalidArgument,
                "Invalid argument.",
                std::nullopt
            }
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidArgument
        );
    }
}