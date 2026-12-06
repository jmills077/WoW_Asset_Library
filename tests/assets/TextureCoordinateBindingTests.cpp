#include <gtest/gtest.h>

#include "wow/assets/TextureCoordinateBinding.h"

namespace wow::assets
{
    TEST(TextureCoordinateBindingTests, DefaultSourceIsUnknown)
    {
        const TextureCoordinateBinding binding;

        EXPECT_EQ(
            binding.source,
            TextureCoordinateSource::Unknown);

        EXPECT_FALSE(binding.hasKnownSource());
    }

    TEST(TextureCoordinateBindingTests, DefaultHasNoTransform)
    {
        const TextureCoordinateBinding binding;

        EXPECT_EQ(
            binding.transformSlot,
            TextureTransformSlot::None);

        EXPECT_FALSE(binding.usesTextureTransform());
    }

    TEST(TextureCoordinateBindingTests, ConstantZeroIsKnown)
    {
        const TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::ConstantZero
        };

        EXPECT_TRUE(binding.hasKnownSource());
        EXPECT_FALSE(binding.usesVertexUV());
        EXPECT_FALSE(binding.usesGeneratedCoordinates());
    }

    TEST(TextureCoordinateBindingTests, UV0UsesVertexCoordinates)
    {
        const TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::UV0
        };

        EXPECT_TRUE(binding.hasKnownSource());
        EXPECT_TRUE(binding.usesVertexUV());
        EXPECT_FALSE(binding.usesGeneratedCoordinates());
    }

    TEST(TextureCoordinateBindingTests, UV1UsesVertexCoordinates)
    {
        const TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::UV1
        };

        EXPECT_TRUE(binding.hasKnownSource());
        EXPECT_TRUE(binding.usesVertexUV());
        EXPECT_FALSE(binding.usesGeneratedCoordinates());
    }

    TEST(TextureCoordinateBindingTests, EnvironmentUsesGeneratedCoordinates)
    {
        const TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::Environment
        };

        EXPECT_TRUE(binding.hasKnownSource());
        EXPECT_TRUE(binding.usesGeneratedCoordinates());
        EXPECT_FALSE(binding.usesVertexUV());
    }

    TEST(TextureCoordinateBindingTests, UnknownSourceDoesNotUseVertexUV)
    {
        const TextureCoordinateBinding binding;

        EXPECT_FALSE(binding.usesVertexUV());
        EXPECT_FALSE(binding.usesGeneratedCoordinates());
    }

    TEST(TextureCoordinateBindingTests, FirstTransformIsRecognized)
    {
        const TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::UV0,
            .transformSlot = TextureTransformSlot::First
        };

        EXPECT_TRUE(binding.usesTextureTransform());
    }

    TEST(TextureCoordinateBindingTests, SecondTransformIsRecognized)
    {
        const TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::UV1,
            .transformSlot = TextureTransformSlot::Second
        };

        EXPECT_TRUE(binding.usesTextureTransform());
    }

    TEST(TextureCoordinateBindingTests, UVCanBeUntransformed)
    {
        const TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::UV1,
            .transformSlot = TextureTransformSlot::None
        };

        EXPECT_TRUE(binding.usesVertexUV());
        EXPECT_FALSE(binding.usesTextureTransform());
    }

    TEST(TextureCoordinateBindingTests, SourceAndTransformAreIndependent)
    {
        const TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::UV0,
            .transformSlot = TextureTransformSlot::Second
        };

        EXPECT_TRUE(binding.usesVertexUV());
        EXPECT_TRUE(binding.usesTextureTransform());

        EXPECT_EQ(
            binding.transformSlot,
            TextureTransformSlot::Second);
    }

    TEST(TextureCoordinateBindingTests, IdenticalBindingsCompareEqual)
    {
        const TextureCoordinateBinding first
        {
            .source = TextureCoordinateSource::UV0,
            .transformSlot = TextureTransformSlot::First
        };

        const auto second = first;

        EXPECT_EQ(first, second);
    }

    TEST(TextureCoordinateBindingTests, DifferentSourcesCompareUnequal)
    {
        const TextureCoordinateBinding first
        {
            .source = TextureCoordinateSource::UV0
        };

        const TextureCoordinateBinding second
        {
            .source = TextureCoordinateSource::UV1
        };

        EXPECT_NE(first, second);
    }

    TEST(TextureCoordinateBindingTests, DifferentTransformsCompareUnequal)
    {
        const TextureCoordinateBinding first
        {
            .source = TextureCoordinateSource::UV0,
            .transformSlot = TextureTransformSlot::First
        };

        const TextureCoordinateBinding second
        {
            .source = TextureCoordinateSource::UV0,
            .transformSlot = TextureTransformSlot::Second
        };

        EXPECT_NE(first, second);
    }

    TEST(TextureCoordinateBindingTests, SupportsCompileTimeEvaluation)
    {
        constexpr TextureCoordinateBinding binding
        {
            .source = TextureCoordinateSource::UV0,
            .transformSlot = TextureTransformSlot::First
        };

        static_assert(binding.hasKnownSource());
        static_assert(binding.usesVertexUV());
        static_assert(binding.usesTextureTransform());
        static_assert(!binding.usesGeneratedCoordinates());

        SUCCEED();
    }
}