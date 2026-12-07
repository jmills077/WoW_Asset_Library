#include "Checksum.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace wow::regression
{
    namespace
    {
        void appendString(
            Checksum& checksum,
            std::string_view text)
        {
            checksum.appendBytes(
                std::as_bytes(
                    std::span<const char>{
                text.data(), text.size()
            }));
        }
    }

    // ---------------------------------------------------------
    // Initialization and known FNV-1a reference values
    // ---------------------------------------------------------

    TEST(ChecksumTests, EmptyChecksumMatchesOffsetBasis)
    {
        const Checksum checksum;

        EXPECT_EQ(checksum.value(), 14695981039346656037ULL);
        EXPECT_EQ(checksum.hex(), "cbf29ce484222325");
    }

    TEST(ChecksumTests, EmptyByteSpanDoesNotChangeChecksum)
    {
        Checksum checksum;

        checksum.appendBytes(std::span<const std::byte>{});

        EXPECT_EQ(checksum.hex(), "cbf29ce484222325");
    }

    TEST(ChecksumTests, SingleByteMatchesKnownReference)
    {
        Checksum checksum;

        checksum.appendUInt8(0x61);

        EXPECT_EQ(checksum.hex(), "af63dc4c8601ec8c");
    }

    TEST(ChecksumTests, HelloMatchesKnownReference)
    {
        Checksum checksum;

        appendString(checksum, "hello");

        EXPECT_EQ(checksum.hex(), "a430d84680aabd0b");
    }

    TEST(ChecksumTests, FoobarMatchesKnownReference)
    {
        Checksum checksum;

        appendString(checksum, "foobar");

        EXPECT_EQ(checksum.hex(), "85944171f73967e8");
    }

    // ---------------------------------------------------------
    // Incremental hashing
    // ---------------------------------------------------------

    TEST(ChecksumTests, IncrementalAppendMatchesSingleAppend)
    {
        Checksum single;
        appendString(single, "foobar");

        Checksum incremental;
        appendString(incremental, "foo");
        appendString(incremental, "bar");

        EXPECT_EQ(incremental.value(), single.value());
    }

    TEST(ChecksumTests, IndividualBytesMatchByteSpan)
    {
        constexpr std::array<std::byte, 4> bytes{
            std::byte{0x00},
            std::byte{0x7F},
            std::byte{0x80},
            std::byte{0xFF}
        };

        Checksum spanChecksum;
        spanChecksum.appendBytes(bytes);

        Checksum byteChecksum;
        byteChecksum.appendUInt8(0x00);
        byteChecksum.appendUInt8(0x7F);
        byteChecksum.appendUInt8(0x80);
        byteChecksum.appendUInt8(0xFF);

        EXPECT_EQ(spanChecksum.value(), byteChecksum.value());
    }

    TEST(ChecksumTests, ByteOrderAffectsChecksum)
    {
        Checksum first;
        first.appendUInt8(0x12);
        first.appendUInt8(0x34);

        Checksum second;
        second.appendUInt8(0x34);
        second.appendUInt8(0x12);

        EXPECT_NE(first.value(), second.value());
    }

    // ---------------------------------------------------------
    // Integer serialization
    // ---------------------------------------------------------

    TEST(ChecksumTests, UInt16UsesLittleEndianByteOrder)
    {
        Checksum actual;
        actual.appendUInt16(0x1234);

        Checksum expected;
        expected.appendUInt8(0x34);
        expected.appendUInt8(0x12);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, UInt32UsesLittleEndianByteOrder)
    {
        Checksum actual;
        actual.appendUInt32(0x12345678);

        Checksum expected;
        expected.appendUInt8(0x78);
        expected.appendUInt8(0x56);
        expected.appendUInt8(0x34);
        expected.appendUInt8(0x12);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, UInt64UsesLittleEndianByteOrder)
    {
        Checksum actual;
        actual.appendUInt64(0x0123456789ABCDEFULL);

        Checksum expected;
        expected.appendUInt8(0xEF);
        expected.appendUInt8(0xCD);
        expected.appendUInt8(0xAB);
        expected.appendUInt8(0x89);
        expected.appendUInt8(0x67);
        expected.appendUInt8(0x45);
        expected.appendUInt8(0x23);
        expected.appendUInt8(0x01);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, UInt32PreservesLeadingZeroBytes)
    {
        Checksum actual;
        actual.appendUInt32(0x00000001);

        Checksum expected;
        expected.appendUInt8(0x01);
        expected.appendUInt8(0x00);
        expected.appendUInt8(0x00);
        expected.appendUInt8(0x00);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, IntegerWidthAffectsChecksum)
    {
        Checksum uint8Checksum;
        uint8Checksum.appendUInt8(1);

        Checksum uint16Checksum;
        uint16Checksum.appendUInt16(1);

        Checksum uint32Checksum;
        uint32Checksum.appendUInt32(1);

        Checksum uint64Checksum;
        uint64Checksum.appendUInt64(1);

        EXPECT_NE(uint8Checksum.value(), uint16Checksum.value());
        EXPECT_NE(uint16Checksum.value(), uint32Checksum.value());
        EXPECT_NE(uint32Checksum.value(), uint64Checksum.value());
    }

    // ---------------------------------------------------------
    // Floating-point serialization
    // ---------------------------------------------------------

    TEST(ChecksumTests, FloatOnePreservesBitRepresentation)
    {
        Checksum actual;
        actual.appendFloat(1.0f);

        Checksum expected;
        expected.appendUInt32(0x3F800000);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, FractionalFloatPreservesBitRepresentation)
    {
        Checksum actual;
        actual.appendFloat(1.5f);

        Checksum expected;
        expected.appendUInt32(0x3FC00000);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, NegativeFloatPreservesBitRepresentation)
    {
        Checksum actual;
        actual.appendFloat(-2.5f);

        Checksum expected;
        expected.appendUInt32(0xC0200000);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, PositiveZeroPreservesBitRepresentation)
    {
        Checksum actual;
        actual.appendFloat(0.0f);

        Checksum expected;
        expected.appendUInt32(0x00000000);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, NegativeZeroPreservesBitRepresentation)
    {
        Checksum actual;
        actual.appendFloat(-0.0f);

        Checksum expected;
        expected.appendUInt32(0x80000000);

        EXPECT_EQ(actual.value(), expected.value());
    }

    TEST(ChecksumTests, PositiveAndNegativeZeroProduceDifferentChecksums)
    {
        Checksum positive;
        positive.appendFloat(0.0f);

        Checksum negative;
        negative.appendFloat(-0.0f);

        EXPECT_NE(positive.value(), negative.value());
    }

    // ---------------------------------------------------------
    // Mixed serialization
    // ---------------------------------------------------------

    TEST(ChecksumTests, MixedTypesPreserveSerializationOrder)
    {
        Checksum actual;

        actual.appendUInt8(0xAB);
        actual.appendUInt16(0x1234);
        actual.appendFloat(1.0f);
        actual.appendUInt32(0x89ABCDEF);

        constexpr std::array<std::byte, 11> bytes{
            std::byte{0xAB},

            std::byte{0x34},
            std::byte{0x12},

            std::byte{0x00},
            std::byte{0x00},
            std::byte{0x80},
            std::byte{0x3F},

            std::byte{0xEF},
            std::byte{0xCD},
            std::byte{0xAB},
            std::byte{0x89}
        };

        Checksum expected;
        expected.appendBytes(bytes);

        EXPECT_EQ(actual.value(), expected.value());
    }

    // ---------------------------------------------------------
    // State management
    // ---------------------------------------------------------

    TEST(ChecksumTests, ResetRestoresOffsetBasis)
    {
        Checksum checksum;

        appendString(checksum, "hello");
        checksum.reset();

        EXPECT_EQ(checksum.value(), 14695981039346656037ULL);
        EXPECT_EQ(checksum.hex(), "cbf29ce484222325");
    }

    TEST(ChecksumTests, ResetAllowsAccumulatorReuse)
    {
        Checksum checksum;

        appendString(checksum, "hello");
        checksum.reset();
        appendString(checksum, "foobar");

        EXPECT_EQ(checksum.hex(), "85944171f73967e8");
    }

    TEST(ChecksumTests, IndependentInstancesMaintainIndependentState)
    {
        Checksum first;
        Checksum second;

        appendString(first, "hello");

        EXPECT_EQ(first.hex(), "a430d84680aabd0b");
        EXPECT_EQ(second.hex(), "cbf29ce484222325");
    }

    TEST(ChecksumTests, ValueRetrievalDoesNotModifyState)
    {
        Checksum checksum;

        appendString(checksum, "hello");

        const auto first = checksum.value();
        const auto second = checksum.value();

        EXPECT_EQ(first, second);
        EXPECT_EQ(first, 0xA430D84680AABD0BULL);
    }

    TEST(ChecksumTests, HexRetrievalDoesNotModifyState)
    {
        Checksum checksum;

        appendString(checksum, "hello");

        const auto originalValue = checksum.value();

        EXPECT_EQ(checksum.hex(), "a430d84680aabd0b");
        EXPECT_EQ(checksum.hex(), "a430d84680aabd0b");
        EXPECT_EQ(checksum.value(), originalValue);
    }

    TEST(ChecksumTests, AppendingAfterRetrievalContinuesAccumulation)
    {
        Checksum checksum;

        appendString(checksum, "foo");

        EXPECT_EQ(checksum.hex().size(), 16u);

        appendString(checksum, "bar");

        EXPECT_EQ(checksum.hex(), "85944171f73967e8");
    }

    // ---------------------------------------------------------
    // Hexadecimal formatting
    // ---------------------------------------------------------

    TEST(ChecksumTests, HexContainsExactlySixteenCharacters)
    {
        Checksum checksum;

        appendString(checksum, "hello");

        EXPECT_EQ(checksum.hex().size(), 16u);
    }

    TEST(ChecksumTests, HexContainsOnlyLowercaseHexadecimalDigits)
    {
        Checksum checksum;

        appendString(checksum, "hello");

        const auto result = checksum.hex();

        EXPECT_EQ(
            result.find_first_not_of("0123456789abcdef"),
            std::string::npos);
    }

    TEST(ChecksumTests, HexPreservesLeadingZeros)
    {
        Checksum checksum;

        appendString(checksum, "ch");

        EXPECT_EQ(checksum.hex(), "08a25607b54a22ae");
        EXPECT_EQ(checksum.hex().size(), 16u);
    }
}