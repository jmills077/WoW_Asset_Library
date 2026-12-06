#include <gtest/gtest.h>

#include "wow/io/FourCC.h"

namespace wow::io
{

    using wow::io::FourCC;

    TEST(FourCCTests, DefaultValueIsZero)
    {
        const FourCC code;

        EXPECT_EQ(code.value(), 0u);
    }

    TEST(FourCCTests, ConstructsFromFourCharacters)
    {
        const FourCC code{ 'M', 'D', '2', '1' };

        EXPECT_EQ(code.value(), 0x3132444Du);
    }

    TEST(FourCCTests, ConstructsFromStringLiteral)
    {
        const FourCC code{ "MD21" };

        EXPECT_EQ(code.value(), 0x3132444Du);
    }

    TEST(FourCCTests, ConstructsFromRawInteger)
    {
        const FourCC code{ 0x3132444Du };

        EXPECT_EQ(code.toString(), "MD21");
    }

    TEST(FourCCTests, SupportsCompileTimeConstruction)
    {
        constexpr FourCC code{ "BLP2" };

        static_assert(code.value() == 0x32504C42u);

        EXPECT_EQ(code.toString(), "BLP2");
    }

    TEST(FourCCTests, ReturnsCharactersInFileOrder)
    {
        constexpr FourCC code{ "SKIN" };

        const auto chars = code.characters();

        EXPECT_EQ(chars[0], 'S');
        EXPECT_EQ(chars[1], 'K');
        EXPECT_EQ(chars[2], 'I');
        EXPECT_EQ(chars[3], 'N');
    }

    TEST(FourCCTests, EqualValuesCompareEqual)
    {
        const FourCC a{ "MD21" };
        const FourCC b{ 0x3132444Du };

        EXPECT_EQ(a, b);
    }

    TEST(FourCCTests, DifferentValuesCompareUnequal)
    {
        EXPECT_NE(FourCC{ "MD20" }, FourCC{ "MD21" });
    }

    TEST(FourCCTests, SupportsOrdering)
    {
        EXPECT_LT(FourCC{ 1u }, FourCC{ 2u });
    }

    TEST(FourCCTests, PreservesEmbeddedNullBytes)
    {
        const FourCC code{ 'A', '\0', 'B', '\0' };

        const auto text = code.toString();

        ASSERT_EQ(text.size(), 4u);

        EXPECT_EQ(text[0], 'A');
        EXPECT_EQ(text[1], '\0');
        EXPECT_EQ(text[2], 'B');
        EXPECT_EQ(text[3], '\0');
    }

    TEST(FourCCTests, PreservesHighBitBytes)
    {
        const FourCC code{
            static_cast<char>(0xFF),
            static_cast<char>(0x80),
            'A',
            'B'
        };

        EXPECT_EQ(code.value(), 0x424180FFu);
    }

    TEST(FourCCTests, RawValueRoundTrips)
    {
        constexpr FourCC original{ "TXID" };

        const FourCC reconstructed{ original.value() };

        EXPECT_EQ(original, reconstructed);
        EXPECT_EQ(reconstructed.toString(), "TXID");
    }
}