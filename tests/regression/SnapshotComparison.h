#pragma once
#include "RegressionSnapshot.h"
#include <string>
#include <vector>
namespace wow::regression {
struct SnapshotComparisonResult {
    std::vector<std::string> inputDifferences;
    std::vector<std::string> behaviorDifferences;
    std::vector<std::string> exportDifferences;
    [[nodiscard]] bool matches() const noexcept {
        return inputDifferences.empty() && behaviorDifferences.empty() && exportDifferences.empty();
    }
};
class SnapshotComparison {
public:
    static SnapshotComparisonResult compare(const RegressionSnapshot& expected, const RegressionSnapshot& actual);
};
}
