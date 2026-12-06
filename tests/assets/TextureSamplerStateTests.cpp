#include <gtest/gtest.h>

#include "wow/assets/TextureSamplerState.h"

namespace wow::assets
{
    TEST(TextureSamplerStateTests, DefaultsToClamp)
    {
        const TextureSamplerState sampler;

        EXPECT_EQ(
            sampler.addressU,
            TextureAddressMode::Clamp);

        EXPECT_EQ(
            sampler.addressV,
            TextureAddressMode::Clamp);
    }

    TEST(TextureSamplerStateTests, AxesAreIndependent)
    {
        TextureSamplerState sampler;

        sampler.addressU = TextureAddressMode::Repeat;

        EXPECT_EQ(
            sampler.addressU,
            TextureAddressMode::Repeat);

        EXPECT_EQ(
            sampler.addressV,
            TextureAddressMode::Clamp);
    }

    TEST(TextureSamplerStateTests, IdenticalStatesCompareEqual)
    {
        const TextureSamplerState first;
        const TextureSamplerState second;

        EXPECT_EQ(first, second);
    }

    TEST(TextureSamplerStateTests, DifferentUStatesCompareUnequal)
    {
        const TextureSamplerState first;

        TextureSamplerState second;
        second.addressU = TextureAddressMode::Repeat;

        EXPECT_NE(first, second);
    }

    TEST(TextureSamplerStateTests, DifferentVStatesCompareUnequal)
    {
        const TextureSamplerState first;

        TextureSamplerState second;
        second.addressV = TextureAddressMode::Repeat;

        EXPECT_NE(first, second);
    }

    TEST(TextureSamplerStateTests, SupportsCompileTimeEvaluation)
    {
        constexpr TextureSamplerState sampler;

        static_assert(
            sampler.addressU == TextureAddressMode::Clamp);

        static_assert(
            sampler.addressV == TextureAddressMode::Clamp);

        SUCCEED();
    }
}