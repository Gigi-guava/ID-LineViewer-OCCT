#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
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

using VectorProgressFn = std::function<void(double progress01, const wchar_t* stage)>;

struct Vec2d {
    double x = 0.0;
    double y = 0.0;
};

struct Vec3d {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct MeshTri3d {
    Vec3d p0;
    Vec3d p1;
    Vec3d p2;
};

struct EdgeSeg3d {
    Vec3d a;
    Vec3d b;
    bool isOutlineCandidate = false;
};

// Camera snapshot safe to pass across threads without touching OpenGL on worker thread
struct CameraSnapshot {
    double eyeX = 0.0, eyeY = 0.0, eyeZ = 500.0;
    double cenX = 0.0, cenY = 0.0, cenZ = 0.0;
    double upX  = 0.0, upY  = 1.0, upZ  = 0.0;
    bool isPerspective = false;
    double focusDist = 500.0;

    // Optional world-space section clipping plane (keeps clipNx*x + clipNy*y + clipNz*z + clipD >= 0)
    bool hasClipPlane = false;
    double clipNx = 0.0, clipNy = 0.0, clipNz = 1.0, clipD = 0.0;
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
    void Optimize(double snapTol = -1.0, double simplifyEps = -1.0);
    bool Empty() const { return outerPaths.empty() && innerPaths.empty(); }
    size_t TotalSegments() const;
};

// Deduplicates overlapping segments, chains connected segments into smooth continuous polylines,
// and applies Ramer-Douglas-Peucker collinear simplification for clean Illustrator/Figma/CAD paths.
void OptimizeVectorPolylines(
    std::vector<VectorPolyline>& paths,
    double snapTol,
    double simplifyEps);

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

// Pure-C++ zero-crash software Z-buffer hidden-line vectorizer (Tier 3 fallback & large assemblies)
bool BuildHiddenLineVectorFromMesh(
    const std::vector<MeshTri3d>& triangles,
    const std::vector<EdgeSeg3d>& edges,
    const CameraSnapshot& camSnap,
    VectorScene& outScene,
    int zBufRes = 2048,
    const VectorProgressFn& progressFn = nullptr,
    const std::atomic<bool>* cancelFlag = nullptr,
    bool* outCanceled = nullptr);

bool SaveVectorToFile(
    const std::wstring& wpath,
    VectorExportFormat fmt,
    const VectorScene& scene,
    const VectorExportOptions& opts,
    std::wstring& outError);

#ifndef IDLV_HEADLESS_TEST
CameraSnapshot CaptureCameraSnapshot(const Handle(Graphic3d_Camera)& cam);

// 3-tier SEH-protected vector HLR extraction:
//   Tier 1: OCCT HLRBRep_Algo (small analytical B-Rep parts)
//   Tier 2: OCCT HLRBRep_PolyAlgo direct BiPoint extraction (medium assemblies)
//   Tier 3: Pure-C++ Software Z-Buffer HLR (large 1000+ part assemblies & universal fallback)
bool ExtractVectorSceneHLR(
    const std::vector<TopoDS_Shape>& visibleShapes,
    const CameraSnapshot& camSnap,
    bool preferPolyAlgo,
    VectorScene& outScene,
    std::wstring& outError,
    const VectorProgressFn& progressFn = nullptr,
    const std::atomic<bool>* cancelFlag = nullptr,
    bool* outCanceled = nullptr);
#endif

} // namespace idlv
