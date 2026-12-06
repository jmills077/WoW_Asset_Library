#include <gtest/gtest.h>

#include <array>

#include "wow/assets/MaterialState.h"

namespace wow::assets
{
    TEST(MaterialStateTests, DefaultStateIsOpaque)
    {
        const MaterialState state;

        EXPECT_EQ(state.blendMode, BlendMode::Opaque);
        EXPECT_FALSE(state.twoSided);
        EXPECT_FALSE(state.unlit);
        EXPECT_TRUE(state.depthTest);
        EXPECT_TRUE(state.depthWrite);
    }

    TEST(MaterialStateTests, DefaultBlendModeIsKnown)
    {
        const MaterialState state;

        EXPECT_TRUE(state.hasKnownBlendMode());
    }

    TEST(MaterialStateTests, UnknownBlendModeIsNotKnown)
    {
        MaterialState state;
        state.blendMode = BlendMode::Unknown;

        EXPECT_FALSE(state.hasKnownBlendMode());
    }

    TEST(MaterialStateTests, MaskedModeUsesAlphaTest)
    {
        MaterialState state;
        state.blendMode = BlendMode::Masked;

        EXPECT_TRUE(state.usesAlphaTest());
    }

    TEST(MaterialStateTests, OnlyMaskedModeUsesAlphaTest)
    {
        constexpr std::array modes
        {
            BlendMode::Unknown,
            BlendMode::Opaque,
            BlendMode::AlphaBlend,
            BlendMode::Additive,
            BlendMode::AlphaAdditive,
            BlendMode::Modulate,
            BlendMode::Modulate2x,
            BlendMode::BlendAdd
        };

        for (const auto mode : modes)
        {
            MaterialState state;
            state.blendMode = mode;

            EXPECT_FALSE(state.usesAlphaTest());
        }
    }

    TEST(MaterialStateTests, OpaqueDoesNotUseBlending)
    {
        const MaterialState state;

        EXPECT_FALSE(state.usesFramebufferBlending());
    }

    TEST(MaterialStateTests, MaskedDoesNotUseBlending)
    {
        MaterialState state;
        state.blendMode = BlendMode::Masked;

        EXPECT_FALSE(state.usesFramebufferBlending());
    }

    TEST(MaterialStateTests, UnknownDoesNotClaimBlending)
    {
        MaterialState state;
        state.blendMode = BlendMode::Unknown;

        EXPECT_FALSE(state.usesFramebufferBlending());
    }

    TEST(MaterialStateTests, BlendedModesUseFramebufferBlending)
    {
        constexpr std::array modes
        {
            BlendMode::AlphaBlend,
            BlendMode::Additive,
            BlendMode::AlphaAdditive,
            BlendMode::Modulate,
            BlendMode::Modulate2x,
            BlendMode::BlendAdd
        };

        for (const auto mode : modes)
        {
            MaterialState state;
            state.blendMode = mode;

            EXPECT_TRUE(state.usesFramebufferBlending());
        }
    }

    TEST(MaterialStateTests, BlendModeDoesNotChangeDepthState)
    {
        MaterialState state;
        state.blendMode = BlendMode::AlphaBlend;

        EXPECT_TRUE(state.depthTest);
        EXPECT_TRUE(state.depthWrite);
    }

    TEST(MaterialStateTests, DepthPropertiesAreIndependent)
    {
        MaterialState state;
        state.depthTest = false;

        EXPECT_FALSE(state.depthTest);
        EXPECT_TRUE(state.depthWrite);
    }

    TEST(MaterialStateTests, IdenticalStatesCompareEqual)
    {
        const MaterialState first;
        const MaterialState second;

        EXPECT_EQ(first, second);
    }

    TEST(MaterialStateTests, DifferentBlendModesCompareUnequal)
    {
        const MaterialState first;

        MaterialState second;
        second.blendMode = BlendMode::Masked;

        EXPECT_NE(first, second);
    }

    TEST(MaterialStateTests, DifferentFlagsCompareUnequal)
    {
        const MaterialState first;

        MaterialState second;
        second.twoSided = true;

        EXPECT_NE(first, second);
    }

    TEST(MaterialStateTests, SupportsCompileTimeEvaluation)
    {
        constexpr MaterialState state;

        static_assert(state.hasKnownBlendMode());
        static_assert(!state.usesAlphaTest());
        static_assert(!state.usesFramebufferBlending());

        SUCCEED();
    }
}