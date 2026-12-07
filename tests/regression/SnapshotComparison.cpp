#include "SnapshotComparison.h"
#include "SnapshotSerializer.h"
#include <nlohmann/json.hpp>
#include <stdexcept>
namespace wow::regression {
namespace {
using Json = nlohmann::ordered_json;
void diff(const Json& a, const Json& b, const std::string& path, std::vector<std::string>& out) {
    if (a == b) return;
    if (a.is_object() && b.is_object()) {
        for (auto it = a.begin(); it != a.end(); ++it) {
            auto p = path + "." + it.key();
            if (!b.contains(it.key())) out.push_back(p + ": missing");
            else diff(it.value(), b.at(it.key()), p, out);
        }
        for (auto it = b.begin(); it != b.end(); ++it)
            if (!a.contains(it.key())) out.push_back(path + "." + it.key() + ": unexpected");
    } else if (a.is_array() && b.is_array()) {
        if (a.size() != b.size()) out.push_back(path + ": expected size " + std::to_string(a.size()) + ", actual " + std::to_string(b.size()));
        for (std::size_t i = 0; i < a.size() && i < b.size(); ++i)
            diff(a.at(i), b.at(i), path + "[" + std::to_string(i) + "]", out);
    } else out.push_back(path + ": expected " + a.dump() + ", actual " + b.dump());
}
}
SnapshotComparisonResult SnapshotComparison::compare(const RegressionSnapshot& expected, const RegressionSnapshot& actual) {
    const auto a = Json::parse(SnapshotSerializer::serialize(expected));
    const auto b = Json::parse(SnapshotSerializer::serialize(actual));
    SnapshotComparisonResult result;
    for (const auto* key : {"assetName", "modelRelativePath", "nativeResources"})
        diff(a.at(key), b.at(key), key, result.inputDifferences);
    // Different inputs invalidate behavioral comparisons.
    if (!result.inputDifferences.empty()) return result;
    for (const auto* key : {"geometry", "renderBatches", "textures"})
        diff(a.at(key), b.at(key), key, result.behaviorDifferences);
    diff(a.at("exports"), b.at("exports"), "exports", result.exportDifferences);
    return result;
}
}
