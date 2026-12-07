#include "SnapshotCapture.h"
#include "SnapshotComparison.h"
#include "SnapshotSerializer.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>
namespace fs = std::filesystem;
using namespace wow::regression;
int main(int argc, char** argv) {
    try {
        if (argc == 4 && std::string_view(argv[1]) == "compare") {
            const auto result = SnapshotComparison::compare(SnapshotSerializer::load(argv[2]), SnapshotSerializer::load(argv[3]));
            for (const auto& s : result.inputDifferences) std::cerr << "Input: " << s << '\n';
            for (const auto& s : result.behaviorDifferences) std::cerr << "Behavior: " << s << '\n';
            for (const auto& s : result.exportDifferences) std::cerr << "Export: " << s << '\n';
            if (result.matches()) std::cout << "Snapshots match\n";
            return result.matches() ? 0 : 1;
        }
        if (argc == 7 && std::string_view(argv[1]) == "capture") {
            const fs::path destination = argv[6];
            if (fs::exists(destination)) throw std::runtime_error("Snapshot already exists; refusing overwrite");
            const auto snapshot = SnapshotCapture::capture(argv[2], argv[3], argv[4], argv[5]);
            if (fs::exists(destination)) throw std::runtime_error("Snapshot destination already exists");
            SnapshotSerializer::save(snapshot, destination);
            std::cout << "Captured " << snapshot.assetName << '\n';
            return 0;
        }
        std::cerr << "Usage:\n  wow_regression_capture capture <root> <model-relative> <manifest-relative> <new-export-dir> <new-json-file>\n  wow_regression_capture compare <expected-json> <actual-json>\n";
        return 2;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 2; }
}
