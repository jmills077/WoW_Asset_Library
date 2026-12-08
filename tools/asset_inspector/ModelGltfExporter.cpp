#include "ModelGltfExporter.h"

#include <iostream>

#include "wow/exporters/GltfModelExporter.h"
#include "wow/loaders/WowExportModelLoader.h"

namespace wow::tools
{
    int runModelGltfExporter(
        const std::filesystem::path& m2Path,
        const std::filesystem::path& manifestPath,
        const std::filesystem::path& exportRoot,
        const std::filesystem::path& outputDirectory)
    {
        std::cout
            << "=== glTF 2.0 Export ===\n\n"
            << "M2 file:          " << m2Path << '\n'
            << "Manifest:         " << manifestPath << '\n'
            << "Export root:      " << exportRoot << '\n'
            << "Output directory: " << outputDirectory << "\n\n";

        const auto loaded = loaders::WowExportModelLoader::load(
            m2Path, manifestPath, exportRoot);

        if (!loaded)
        {
            std::cerr << "Error: " << loaded.error().message << '\n';
            return 1;
        }

        exporters::GltfModelExportOptions options;
        options.filenameStem = m2Path.stem().string();

        const auto exported = exporters::GltfModelExporter::exportModel(
            loaded.value().resolvedModel.model,
            loaded.value().resourceIndex,
            outputDirectory,
            options);

        if (!exported)
        {
            std::cerr << "Error: " << exported.error().message << '\n';
            return 1;
        }

        const auto& report = exported.value();

        std::cout
            << "glTF file:   " << report.gltfPath << '\n'
            << "Binary:      " << report.binPath << '\n'
            << "Vertices:    " << report.vertexCount << '\n'
            << "Triangles:   " << report.triangleCount << '\n'
            << "Primitives:  " << report.primitiveCount << '\n'
            << "Materials:   " << report.materialCount << '\n'
            << "Textures:    " << report.texturePaths.size() << '\n'
            << "\nglTF export: PASSED\n";

        return 0;
    }
}
