#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

#include "wow/assets/MeshSection.h"

namespace wow::assets
{
    TEST(MeshSectionTests, DefaultSectionIsEmpty)
    {
        const MeshSection section;

        EXPECT_EQ(section.firstIndex, 0u);
        EXPECT_EQ(section.indexCount, 0u);
        EXPECT_EQ(section.triangleCount(), 0u);
        EXPECT_TRUE(section.empty());
    }

    TEST(MeshSectionTests, StoresIndexRange)
    {
        const MeshSection section{ 270, 198 };

        EXPECT_EQ(section.firstIndex, 270u);
        EXPECT_EQ(section.indexCount, 198u);
    }

    TEST(MeshSectionTests, CalculatesTriangleCount)
    {
        const MeshSection section{ 270, 198 };

        EXPECT_EQ(section.triangleCount(), 66u);
    }

    TEST(MeshSectionTests, NonemptySection)
    {
        const MeshSection section{ 0, 3 };

        EXPECT_FALSE(section.empty());
    }

    TEST(MeshSectionTests, EmptySectionCanHaveNonzeroStart)
    {
        const MeshSection section{ 12, 0 };

        EXPECT_TRUE(section.empty());
    }

    TEST(MeshSectionTests, AcceptsTriangleAlignedRange)
    {
        const MeshSection section{ 3, 9 };

        EXPECT_TRUE(section.isTriangleAligned());
    }

    TEST(MeshSectionTests, RejectsMisalignedStart)
    {
        const MeshSection section{ 1, 6 };

        EXPECT_FALSE(section.isTriangleAligned());
    }

    TEST(MeshSectionTests, RejectsMisalignedCount)
    {
        const MeshSection section{ 3, 7 };

        EXPECT_FALSE(section.isTriangleAligned());
    }

    TEST(MeshSectionTests, AcceptsEmptyAlignedSection)
    {
        const MeshSection section{ 0, 0 };

        EXPECT_TRUE(section.isTriangleAligned());
    }

    TEST(MeshSectionTests, AcceptsRangeWithinBuffer)
    {
        const MeshSection section{ 3, 6 };

        EXPECT_TRUE(section.isWithin(12));
    }

    TEST(MeshSectionTests, AcceptsEntireBuffer)
    {
        const MeshSection section{ 0, 12 };

        EXPECT_TRUE(section.isWithin(12));
    }

    TEST(MeshSectionTests, AcceptsRangeEndingAtBufferEnd)
    {
        const MeshSection section{ 6, 6 };

        EXPECT_TRUE(section.isWithin(12));
    }

    TEST(MeshSectionTests, AcceptsEmptySectionAtBufferEnd)
    {
        const MeshSection section{ 12, 0 };

        EXPECT_TRUE(section.isWithin(12));
    }

    TEST(MeshSectionTests, RejectsStartBeyondBuffer)
    {
        const MeshSection section{ 15, 0 };

        EXPECT_FALSE(section.isWithin(12));
    }

    TEST(MeshSectionTests, RejectsRangeBeyondBuffer)
    {
        const MeshSection section{ 9, 6 };

        EXPECT_FALSE(section.isWithin(12));
    }

    TEST(MeshSectionTests, RejectsOverflowingRange)
    {
        constexpr auto maxValue =
            std::numeric_limits<std::uint32_t>::max();

        const MeshSection section{ maxValue, 3 };

        EXPECT_FALSE(section.isWithin(maxValue));
    }

    TEST(MeshSectionTests, EqualSectionsCompareEqual)
    {
        const MeshSection first{ 3, 6 };
        const MeshSection second{ 3, 6 };

        EXPECT_EQ(first, second);
    }

    TEST(MeshSectionTests, DifferentStartsCompareUnequal)
    {
        const MeshSection first{ 3, 6 };
        const MeshSection second{ 6, 6 };

        EXPECT_NE(first, second);
    }

    TEST(MeshSectionTests, DifferentCountsCompareUnequal)
    {
        const MeshSection first{ 3, 6 };
        const MeshSection second{ 3, 9 };

        EXPECT_NE(first, second);
    }

    TEST(MeshSectionTests, SupportsCompileTimeEvaluation)
    {
        constexpr MeshSection section{ 3, 6 };

        static_assert(section.triangleCount() == 2);
        static_assert(!section.empty());
        static_assert(section.isTriangleAligned());
        static_assert(section.isWithin(9));
        static_assert(!section.isWithin(8));

        SUCCEED();
    }
}