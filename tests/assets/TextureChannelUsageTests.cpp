#include <gtest/gtest.h>

#include "wow/assets/TextureChannelUsage.h"

namespace wow::assets
{
    TEST(TextureChannelUsageTests, DefaultIsEmpty)
    {
        const TextureChannelUsage usage;

        EXPECT_TRUE(usage.empty());
        EXPECT_FALSE(usage.isUsed());
    }

    TEST(TextureChannelUsageTests, RgbOnlyIsUsed)
    {
        const TextureChannelUsage usage{ true, false };

        EXPECT_TRUE(usage.isUsed());
        EXPECT_FALSE(usage.empty());
        EXPECT_FALSE(usage.alpha);
    }

    TEST(TextureChannelUsageTests, AlphaOnlyIsUsed)
    {
        const TextureChannelUsage usage{ false, true };

        EXPECT_TRUE(usage.isUsed());
        EXPECT_FALSE(usage.empty());
        EXPECT_FALSE(usage.rgb);
    }

    TEST(TextureChannelUsageTests, BothChannelsAreUsed)
    {
        const TextureChannelUsage usage{ true, true };

        EXPECT_TRUE(usage.isUsed());
        EXPECT_FALSE(usage.empty());
    }

    TEST(TextureChannelUsageTests, CombinesChannels)
    {
        const TextureChannelUsage rgb{ true, false };
        const TextureChannelUsage alpha{ false, true };
        const TextureChannelUsage expected{ true, true };

        EXPECT_EQ(rgb.combinedWith(alpha), expected);
    }

    TEST(TextureChannelUsageTests, CombinationWithEmptyIsIdentity)
    {
        const TextureChannelUsage usage{ true, false };

        EXPECT_EQ(usage.combinedWith({}), usage);
    }

    TEST(TextureChannelUsageTests, EqualityIncludesBothChannels)
    {
        const TextureChannelUsage rgb{ true, false };
        const TextureChannelUsage alpha{ false, true };
        const TextureChannelUsage both{ true, true };

        EXPECT_NE(rgb, alpha);
        EXPECT_NE(rgb, both);
        EXPECT_NE(alpha, both);
    }

    TEST(TextureChannelUsageTests, SupportsCompileTimeEvaluation)
    {
        constexpr TextureChannelUsage rgb{ true, false };
        constexpr TextureChannelUsage alpha{ false, true };

        constexpr auto combined =
            rgb.combinedWith(alpha);

        static_assert(combined.rgb);
        static_assert(combined.alpha);
        static_assert(combined.isUsed());

        SUCCEED();
    }
}