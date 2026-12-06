#include <gtest/gtest.h>

#include "wow/assets/TextureReference.h"

namespace wow::assets
{
    TEST(TextureReferenceTests, DefaultReferenceHasNoIdentity)
    {
        const TextureReference reference;

        EXPECT_FALSE(reference.hasFileDataId());
        EXPECT_FALSE(reference.hasFilename());
        EXPECT_FALSE(reference.hasIdentity());
    }

    TEST(TextureReferenceTests, AcceptsFileDataId)
    {
        TextureReference reference;
        reference.fileDataId = 190374;

        EXPECT_TRUE(reference.hasFileDataId());
        EXPECT_TRUE(reference.hasIdentity());
        EXPECT_FALSE(reference.hasFilename());
    }

    TEST(TextureReferenceTests, ZeroIsNotValidFileDataId)
    {
        TextureReference reference;
        reference.fileDataId = 0;

        EXPECT_FALSE(reference.hasFileDataId());
        EXPECT_FALSE(reference.hasIdentity());
    }

    TEST(TextureReferenceTests, AcceptsFilename)
    {
        TextureReference reference;
        reference.filename = "world/texture.blp";

        EXPECT_TRUE(reference.hasFilename());
        EXPECT_TRUE(reference.hasIdentity());
        EXPECT_FALSE(reference.hasFileDataId());
    }

    TEST(TextureReferenceTests, AcceptsBothIdentifiers)
    {
        TextureReference reference;
        reference.fileDataId = 190374;
        reference.filename = "world/texture.blp";

        EXPECT_TRUE(reference.hasFileDataId());
        EXPECT_TRUE(reference.hasFilename());
        EXPECT_TRUE(reference.hasIdentity());
    }

    TEST(TextureReferenceTests, FilenameProvidesIdentityWithZeroId)
    {
        TextureReference reference;
        reference.fileDataId = 0;
        reference.filename = "world/texture.blp";

        EXPECT_FALSE(reference.hasFileDataId());
        EXPECT_TRUE(reference.hasIdentity());
    }

    TEST(TextureReferenceTests, IdenticalReferencesCompareEqual)
    {
        const TextureReference first
        {
            .fileDataId = 190374,
            .filename = "world/texture.blp"
        };

        const auto second = first;

        EXPECT_EQ(first, second);
    }

    TEST(TextureReferenceTests, DifferentIdsCompareUnequal)
    {
        const TextureReference first
        {
            .fileDataId = 190374
        };

        const TextureReference second
        {
            .fileDataId = 190416
        };

        EXPECT_NE(first, second);
    }

    TEST(TextureReferenceTests, EqualityIncludesFilename)
    {
        const TextureReference first
        {
            .fileDataId = 190374,
            .filename = "first.blp"
        };

        const TextureReference second
        {
            .fileDataId = 190374,
            .filename = "second.blp"
        };

        EXPECT_NE(first, second);
    }
}