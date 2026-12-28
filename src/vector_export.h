#pragma once

#include <cstdint>
#include <string>
#include <vector>

#ifndef IDLV_HEADLESS_TEST
#include <Graphic3d_Camera.hxx>
#include <TopoDS_Shape.hxx>
#endif

namespace idlv {

enum class VectorExportFormat {
    SVG = 0,
    PDF,
    DXF
};

struct Vec2d {
    double x = 0.0;
    double y = 0.0;
};

struct VectorPolyline {
    std::vector<Vec2d> pts;
};

struct VectorScene {
    std::vector<VectorPolyline> outerPaths; // Outer silhouette / outline curves
    std::vector<VectorPolyline> innerPaths; // Visible sharp & tangent feature edges
    double minX = 0.0;
    double minY = 0.0;
    double maxX = 0.0;
    double maxY = 0.0;
    bool hasBounds = false;

    void ComputeBounds();
    bool Empty() const { return outerPaths.empty() && innerPaths.empty(); }
    size_t TotalSegments() const;
};

struct VectorExportOptions {
    float outerWidthPx = 3.2f;       // Stroke width for outer silhouette layer
    float innerWidthPx = 0.9f;       // Stroke width for internal feature edges layer
    bool transparentBg = true;       // If false, fill canvas with bgRGB in SVG/PDF
    uint8_t bgR = 255;
    uint8_t bgG = 255;
    uint8_t bgB = 255;
    double marginMm = 10.0;          // Margin around drawing in SVG/PDF
    double targetWidthMm = 210.0;    // Target document width (mm) for SVG/PDF scaling
};

// Pure-C++ zero-dependency vector writers (also verified by headless unit tests)
bool WriteVectorSVG(const VectorScene& scene, const VectorExportOptions& opts, std::string& outSvg);
bool WriteVectorPDF(const VectorScene& scene, const VectorExportOptions& opts, std::string& outPdf);
bool WriteVectorDXF(const VectorScene& scene, const VectorExportOptions& opts, std::string& outDxf);

bool SaveVectorToFile(
    const std::wstring& wpath,
    VectorExportFormat fmt,
    const VectorScene& scene,
    const VectorExportOptions& opts,
    std::wstring& outError);

#ifndef IDLV_HEADLESS_TEST
// Camera snapshot safe to pass across threads without touching OpenGL on worker thread
struct CameraSnapshot {
    double eyeX = 0.0, eyeY = 0.0, eyeZ = 500.0;
    double cenX = 0.0, cenY = 0.0, cenZ = 0.0;
    double upX  = 0.0, upY  = 1.0, upZ  = 0.0;
    bool isPerspective = false;
    double focusDist = 500.0;
};

CameraSnapshot CaptureCameraSnapshot(const Handle(Graphic3d_Camera)& cam);

// Extracts visible outer silhouette & internal feature edges via OCCT HLRBRep_Algo
// (with automatic HLRBRep_PolyAlgo fallback for triangulated mesh-only STL/3MF shapes).
bool ExtractVectorSceneHLR(
    const std::vector<TopoDS_Shape>& visibleShapes,
    const CameraSnapshot& camSnap,
    bool preferPolyAlgo,
    VectorScene& outScene,
    std::wstring& outError);
#endif

} // namespace idlv
