#include <gtest/gtest.h>

#include "wow/assets/TextureBinding.h"

namespace wow::assets
{
    TEST(TextureBindingTests, DefaultBindingHasNoIdentity)
    {
        const TextureBinding binding;

        EXPECT_FALSE(binding.hasTextureIdentity());
    }

    TEST(TextureBindingTests, DefaultBindingHasUnknownCoordinates)
    {
        const TextureBinding binding;

        EXPECT_FALSE(binding.hasKnownCoordinates());
    }

    TEST(TextureBindingTests, DefaultBindingHasNoUsage)
    {
        const TextureBinding binding;

        EXPECT_FALSE(binding.isUsedByCalculations());
        EXPECT_FALSE(binding.isUsedByPreview());
    }

    TEST(TextureBindingTests, RecognizesFileDataId)
    {
        TextureBinding binding;

        binding.reference.fileDataId = 201609;

        EXPECT_TRUE(binding.hasTextureIdentity());
    }

    TEST(TextureBindingTests, RecognizesFilename)
    {
        TextureBinding binding;

        binding.reference.filename = "texture.blp";

        EXPECT_TRUE(binding.hasTextureIdentity());
    }

    TEST(TextureBindingTests, RecognizesVertexCoordinates)
    {
        TextureBinding binding;

        binding.coordinates =
        {
            TextureCoordinateSource::UV0,
            TextureTransformSlot::First
        };

        EXPECT_TRUE(binding.hasKnownCoordinates());
    }

    TEST(TextureBindingTests, RecognizesConstantZeroCoordinates)
    {
        TextureBinding binding;

        binding.coordinates.source =
            TextureCoordinateSource::ConstantZero;

        EXPECT_TRUE(binding.hasKnownCoordinates());
    }

    TEST(TextureBindingTests, CombinesAllCalculationUsage)
    {
        TextureBinding binding;

        binding.diffuseUsage.rgb = true;
        binding.specularUsage.alpha = true;

        const TextureChannelUsage expected{ true, true };

        EXPECT_EQ(
            binding.allCalculationUsage(),
            expected);
    }

    TEST(TextureBindingTests, PotentialPreviewExcludesSpecular)
    {
        TextureBinding binding;

        binding.diffuseUsage.rgb = true;
        binding.specularUsage.alpha = true;

        const TextureChannelUsage expected{ true, false };

        EXPECT_EQ(
            binding.potentialPreviewUsage(),
            expected);
    }

    TEST(TextureBindingTests, PotentialPreviewIncludesDiscardAlpha)
    {
        TextureBinding binding;

        binding.diffuseUsage.rgb = true;
        binding.discardAlphaUsage.alpha = true;

        const TextureChannelUsage expected{ true, true };

        EXPECT_EQ(
            binding.potentialPreviewUsage(),
            expected);
    }

    TEST(TextureBindingTests, EffectivePreviewUsageIsIndependent)
    {
        TextureBinding binding;

        binding.specularUsage.rgb = true;

        EXPECT_TRUE(binding.isUsedByCalculations());
        EXPECT_FALSE(binding.isUsedByPreview());
    }

    TEST(TextureBindingTests, DetectsEffectivePreviewUsage)
    {
        TextureBinding binding;

        binding.effectivePreviewUsage.alpha = true;

        EXPECT_TRUE(binding.isUsedByPreview());
    }

    TEST(TextureBindingTests, EqualityIncludesSlot)
    {
        const TextureBinding first;
        auto second = first;

        second.slot = 1;

        EXPECT_NE(first, second);
    }

    TEST(TextureBindingTests, EqualityIncludesTextureIdentity)
    {
        TextureBinding first;

        first.reference.fileDataId = 100;

        auto second = first;

        second.reference.fileDataId = 200;

        EXPECT_NE(first, second);
    }

    TEST(TextureBindingTests, EqualityIncludesEffectiveUsage)
    {
        const TextureBinding first;
        auto second = first;

        second.effectivePreviewUsage.alpha = true;

        EXPECT_NE(first, second);
    }
}