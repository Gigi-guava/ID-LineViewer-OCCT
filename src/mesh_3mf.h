#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#ifndef IDLV_HEADLESS_TEST
#include <Poly_Triangulation.hxx>
#include <Quantity_Color.hxx>
#include <TopoDS_Shape.hxx>
#endif

namespace idlv {

struct MeshVec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct MeshTri {
    uint32_t v1 = 0;
    uint32_t v2 = 0;
    uint32_t v3 = 0;
};

struct MeshPartData {
    std::string name; // UTF-8
    std::vector<MeshVec3> vertices;
    std::vector<MeshTri> triangles;
    bool hasColor = false;
    uint8_t r = 220;
    uint8_t g = 220;
    uint8_t b = 220;
};

// Pure-C++ ZIP reader (zlib raw DEFLATE + STORED) & 3MF XML model parser
// Verified by headless unit tests on Linux & Windows!
bool ExtractZipEntryFromMemory(
    const uint8_t* zipData,
    size_t zipSize,
    const std::string& targetPathLower,
    std::string& outContent,
    bool suffixMatch = false);

bool Parse3MFModelXml(
    const std::string& xml,
    std::vector<MeshPartData>& outParts,
    std::string& outError);

bool Load3MFFromMemory(
    const uint8_t* zipData,
    size_t zipSize,
    std::vector<MeshPartData>& outParts,
    std::string& outError);

bool Load3MFFromFile(
    const std::wstring& wpath,
    std::vector<MeshPartData>& outParts,
    std::wstring& outError);

#ifndef IDLV_HEADLESS_TEST
// Converts a Poly_Triangulation (from STL or 3MF) into a TopoDS_Shape containing a
// triangulated TopoDS_Face PLUS sharp crease & open boundary TopoDS_Edges so Line-Art mode
// renders crisp CAD-like feature lines on STL / 3MF meshes!
TopoDS_Shape BuildOcctShapeFromTriangulation(
    const Handle(Poly_Triangulation)& tri,
    double creaseAngleDeg = 28.0);

TopoDS_Shape BuildOcctShapeFromMeshPart(
    const MeshPartData& part,
    double creaseAngleDeg = 28.0);
#endif

} // namespace idlv
