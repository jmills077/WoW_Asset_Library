#include "M2ObjExporter.h"

#include <iostream>
#include <string_view>

#include "wow/core/Error.h"
#include "wow/exporters/ObjWriter.h"
#include "wow/loaders/M2ModelLoader.h"

namespace wow::tools
{
    namespace
    {
        int reportFailure(
            std::string_view stage,
            const core::Error& error)
        {
            std::cerr
                << stage << " failed: "
                << error.message << '\n';

            if (error.offset)
            {
                std::cerr
                    << "Error offset: "
                    << *error.offset << '\n';
            }

            return 1;
        }
    }

    // Geometry-only OBJ export from a loose M2 + SKIN pair.
    // Uses the same loading pipeline as every other consumer
    // (M2ModelLoader) rather than calling each parser by hand.
    int runM2ObjExporter(
        const std::filesystem::path& m2Path,
        const std::filesystem::path& skinPath,
        const std::filesystem::path& outputPath)
    {
        std::cout
            << "M2:   " << m2Path.string() << '\n'
            << "SKIN: " << skinPath.string() << "\n\n";

        const auto loaded =
            loaders::M2ModelLoader::load(m2Path, skinPath);

        if (!loaded)
        {
            return reportFailure("Model loading", loaded.error());
        }

        const auto& model = loaded.value().model;
        const auto& mesh = model.mesh();
        const auto& bounds = model.boundingBox();

        std::cout
            << "Name:      " << model.name() << '\n'
            << "Vertices:  " << model.vertexCount() << '\n'
            << "Indices:   " << model.indexCount() << '\n'
            << "Triangles: " << model.triangleCount() << '\n'
            << "Sections:  " << model.sectionCount() << '\n'
            << "Batches:   " << model.renderBatchCount() << '\n'
            << "Bounds:    ("
            << bounds.min.x << ", "
            << bounds.min.y << ", "
            << bounds.min.z << ") - ("
            << bounds.max.x << ", "
            << bounds.max.y << ", "
            << bounds.max.z << ")\n\n";

        exporters::ObjWriteOptions options;

        options.coordinateSystem =
            exporters::ObjCoordinateSystem::YUp;

        options.uvChannel = 0;

        options.flipV = true;

        const auto exported =
            exporters::ObjWriter::write(outputPath, mesh, options);

        if (!exported)
        {
            return reportFailure("OBJ export", exported.error());
        }

        std::cout
            << "OBJ export: PASSED (Y-up, UV0, flipped V)\n"
            << "Generated: " << outputPath.string() << '\n';

        return 0;
    }
}
