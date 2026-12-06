#include "M2ObjExporter.h"

#include <iomanip>
#include <iostream>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"

#include "wow/formats/m2/M2ContainerParser.h"
#include "wow/formats/m2/M2HeaderParser.h"
#include "wow/formats/m2/M2VertexParser.h"

#include "wow/formats/skin/SkinHeaderParser.h"
#include "wow/formats/skin/SkinTopologyParser.h"

#include "wow/assembly/M2MeshAssembler.h"
#include "wow/exporters/ObjWriter.h"

namespace wow::tools
{
    namespace
    {
        int reportFailure(
            const char* stage,
            const core::Error& error)
        {
            std::cerr
                << '\n'
                << stage << ": FAILED\n"
                << "Error: " << error.message << '\n'
                << "Error code: "
                << static_cast<unsigned int>(
                    error.code)
                << '\n';

            if (error.offset)
            {
                std::cerr
                    << "Offset: "
                    << *error.offset
                    << " (0x"
                    << std::hex
                    << *error.offset
                    << std::dec
                    << ")\n";
            }

            return 1;
        }

        void printVector3(
            const math::Vector3& value)
        {
            std::cout
                << '('
                << value.x << ", "
                << value.y << ", "
                << value.z << ')';
        }

        void printMeshInfo(
            const assets::StaticMesh& mesh,
            const math::BoundingBox& nativeBounds)
        {
            std::cout
                << "\n========================================\n"
                << "Assembled mesh\n"
                << "========================================\n\n"
                << "Vertices:  "
                << mesh.vertexCount() << '\n'
                << "Indices:   "
                << mesh.indexCount() << '\n'
                << "Triangles: "
                << mesh.triangleCount() << '\n';

            const auto oldFlags = std::cout.flags();

            const auto oldPrecision =
                std::cout.precision();

            std::cout
                << std::fixed
                << std::setprecision(9);

            const auto& bounds = mesh.boundingBox();

            std::cout << "\nCalculated bounding box:\n";

            std::cout << "  Min: ";
            printVector3(bounds.min);
            std::cout << '\n';

            std::cout << "  Max: ";
            printVector3(bounds.max);
            std::cout << '\n';

            std::cout << "\nNative M2 bounding box:\n";

            std::cout << "  Min: ";
            printVector3(nativeBounds.min);
            std::cout << '\n';

            std::cout << "  Max: ";
            printVector3(nativeBounds.max);
            std::cout << '\n';

            std::cout.flags(oldFlags);
            std::cout.precision(oldPrecision);

            std::cout
                << "\nExact bounding box match: "
                << (bounds == nativeBounds
                    ? "Yes" : "No")
                << '\n';
        }
    }

    int runM2ObjExporter(
        const std::filesystem::path& m2Path,
        const std::filesystem::path& skinPath,
        const std::filesystem::path& outputPath)
    {
        std::cout
            << "========================================\n"
            << "WoW Native OBJ Exporter\n"
            << "========================================\n\n"
            << "M2 file:   " << m2Path.string() << '\n'
            << "SKIN file: " << skinPath.string() << '\n'
            << "OBJ file:  " << outputPath.string() << '\n';

        // Prevent accidentally overwriting input assets.

        if (outputPath.extension() != ".obj")
        {
            std::cerr
                << "\nOutput path must have "
                << "the .obj extension.\n";

            return 1;
        }

        std::cout << "\nLoading M2...\n";

        const auto m2FileResult =
            io::BinaryFile::load(m2Path);

        if (!m2FileResult)
        {
            return reportFailure(
                "M2 file loading",
                m2FileResult.error());
        }

        const auto containerResult =
            formats::m2::M2ContainerParser::parse(
                m2FileResult.value().data());

        if (!containerResult)
        {
            return reportFailure(
                "M2 container parsing",
                containerResult.error());
        }

        const auto& container =
            containerResult.value();

        const auto headerResult =
            formats::m2::M2HeaderParser::parse(
                container.modelData());

        if (!headerResult)
        {
            return reportFailure(
                "MD20 header parsing",
                headerResult.error());
        }

        const auto& header =
            headerResult.value();

        const auto verticesResult =
            formats::m2::M2VertexParser::parse(
                container.modelData(),
                header.vertices);

        if (!verticesResult)
        {
            return reportFailure(
                "M2 vertex parsing",
                verticesResult.error());
        }

        const auto& vertices =
            verticesResult.value();

        std::cout
            << "Model name: " << header.name << '\n'
            << "M2 version: " << header.version << '\n'
            << "M2 vertices: " << vertices.size() << '\n'
            << "M2 parsing: PASSED\n";

        std::cout << "\nLoading SKIN...\n";

        const auto skinFileResult =
            io::BinaryFile::load(skinPath);

        if (!skinFileResult)
        {
            return reportFailure(
                "SKIN file loading",
                skinFileResult.error());
        }

        const auto& skinFile =
            skinFileResult.value();

        const auto skinHeaderResult =
            formats::skin::SkinHeaderParser::parse(
                skinFile.data());

        if (!skinHeaderResult)
        {
            return reportFailure(
                "SKIN header parsing",
                skinHeaderResult.error());
        }

        const auto topologyResult =
            formats::skin::SkinTopologyParser::parse(
                skinFile.data(),
                skinHeaderResult.value());

        if (!topologyResult)
        {
            return reportFailure(
                "SKIN topology parsing",
                topologyResult.error());
        }

        const auto& topology =
            topologyResult.value();

        std::cout
            << "Vertex lookup entries: "
            << topology.vertexLookupCount() << '\n'
            << "Triangle indices: "
            << topology.triangleIndexCount() << '\n'
            << "Triangles: "
            << topology.triangleCount() << '\n'
            << "SKIN parsing: PASSED\n";

        std::cout << "\nAssembling mesh...\n";

        const auto meshResult =
            assembly::M2MeshAssembler::assemble(
                vertices,
                topology);

        if (!meshResult)
        {
            return reportFailure(
                "Mesh assembly",
                meshResult.error());
        }

        const auto& mesh =
            meshResult.value();

        printMeshInfo(
            mesh,
            header.boundingBox);

        std::cout << "\nMesh assembly: PASSED\n";

        std::cout
            << "\n========================================\n"
            << "OBJ export\n"
            << "========================================\n\n";

        exporters::ObjWriteOptions options;

        options.coordinateSystem =
            exporters::ObjCoordinateSystem::YUp;

        options.uvChannel = 0;

        options.flipV = true;

        std::cout
            << "Coordinate system: Y-up\n"
            << "UV channel:        "
            << options.uvChannel << '\n'
            << "Flip V:            "
            << (options.flipV ? "Yes" : "No")
            << '\n';

        const auto exportResult =
            exporters::ObjWriter::write(
                outputPath,
                mesh,
                options);

        if (!exportResult)
        {
            return reportFailure(
                "OBJ export",
                exportResult.error());
        }

        std::cout
            << "\n========================================\n"
            << "OBJ export: PASSED\n"
            << "========================================\n\n"
            << "Generated: "
            << outputPath.string()
            << '\n';

        return 0;
    }
}