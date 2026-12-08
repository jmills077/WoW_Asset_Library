#include <gtest/gtest.h>

#include <memory>
#include <string>

#include "wow/core/Result.h"
#include "wow/core/Try.h"

namespace
{
    using wow::core::Error;
    using wow::core::ErrorCode;
    using wow::core::Result;

    Result<int> parseNumber(bool succeed)
    {
        if (!succeed)
        {
            return Result<int>::failure(
                Error{ ErrorCode::InvalidData, "bad number", 12 });
        }

        return Result<int>::success(41);
    }

    Result<void> validate(bool succeed)
    {
        if (!succeed)
        {
            return Result<void>::failure(
                Error{ ErrorCode::OutOfBounds, "out of range", std::nullopt });
        }

        return Result<void>::success();
    }

    Result<std::string> pipeline(bool parseOk, bool validateOk)
    {
        WOW_TRY(const int number, parseNumber(parseOk), "number stage");
        WOW_TRY_VOID(validate(validateOk), "validation stage");

        return Result<std::string>::success(std::to_string(number + 1));
    }

    Result<std::unique_ptr<int>> makeMoveOnly()
    {
        return Result<std::unique_ptr<int>>::success(
            std::make_unique<int>(7));
    }

    Result<int> unwrapMoveOnly()
    {
        WOW_TRY(auto pointer, makeMoveOnly(), "move-only stage");
        return Result<int>::success(*pointer);
    }
}

TEST(TryTests, SuccessPathYieldsValue)
{
    const auto result = pipeline(true, true);

    ASSERT_TRUE(result);
    EXPECT_EQ(result.value(), "42");
}

TEST(TryTests, FailurePropagatesWithContext)
{
    const auto result = pipeline(false, true);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, ErrorCode::InvalidData);
    EXPECT_EQ(result.error().message, "number stage: bad number");
    EXPECT_EQ(result.error().offset, 12u);
}

TEST(TryTests, VoidFailurePropagatesWithContext)
{
    const auto result = pipeline(true, false);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, ErrorCode::OutOfBounds);
    EXPECT_EQ(result.error().message, "validation stage: out of range");
}

TEST(TryTests, SupportsMoveOnlyValues)
{
    const auto result = unwrapMoveOnly();

    ASSERT_TRUE(result);
    EXPECT_EQ(result.value(), 7);
}

TEST(TryTests, FailureConvertsToAnyResultType)
{
    const Result<double> result =
        wow::core::Failure{ Error{ ErrorCode::Unknown, "x", std::nullopt } };

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().message, "x");
}

TEST(ResultDeathTests, ValueOnFailureAbortsInEveryBuild)
{
    const auto result = Result<int>::failure(
        Error{ ErrorCode::Unknown, "no value", std::nullopt });

    EXPECT_DEATH((void)result.value(), "value\\(\\) called on a failed result");
}

TEST(ResultDeathTests, ErrorOnSuccessAbortsInEveryBuild)
{
    const auto result = Result<int>::success(1);

    EXPECT_DEATH((void)result.error(), "error\\(\\) called on a successful result");
}
