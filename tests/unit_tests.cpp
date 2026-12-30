#include "mesh_3mf.h"
#include "vector_export.h"

#include <zlib.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#define CHECK(expr)                                                                         \
    do {                                                                                    \
        if (!(expr)) {                                                                      \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << ": " #expr << "\n";    \
            std::abort();                                                                   \
        }                                                                                   \
    } while (0)

static void AppendLE16(std::vector<uint8_t>& buf, uint16_t v) {
    buf.push_back(static_cast<uint8_t>(v & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
}

static void AppendLE32(std::vector<uint8_t>& buf, uint32_t v) {
    buf.push_back(static_cast<uint8_t>(v & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
}

static std::vector<uint8_t> BuildSyntheticZip(const std::string& entryName, const std::string& payload, bool deflate) {
    std::vector<uint8_t> compData;
    uint16_t method = 0;
    if (deflate) {
        method = 8;
        z_stream zs = {};
        int rc = deflateInit2(&zs, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY);
        CHECK(rc == Z_OK);
        compData.resize(payload.size() + 64);
        zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(payload.data()));
        zs.avail_in = static_cast<uInt>(payload.size());
        zs.next_out = compData.data();
        zs.avail_out = static_cast<uInt>(compData.size());
        rc = ::deflate(&zs, Z_FINISH);
        CHECK(rc == Z_STREAM_END);
        compData.resize(zs.total_out);
        deflateEnd(&zs);
    } else {
        compData.assign(payload.begin(), payload.end());
    }

    const uint32_t crc = static_cast<uint32_t>(
        crc32(0L, reinterpret_cast<const Bytef*>(payload.data()), static_cast<uInt>(payload.size())));
    const uint32_t compSz = static_cast<uint32_t>(compData.size());
    const uint32_t uncompSz = static_cast<uint32_t>(payload.size());
    const uint16_t nameLen = static_cast<uint16_t>(entryName.size());

    std::vector<uint8_t> zip;
    // Local file header
    AppendLE32(zip, 0x04034b50u);
    AppendLE16(zip, 20);
    AppendLE16(zip, 0);
    AppendLE16(zip, method);
    AppendLE16(zip, 0);
    AppendLE16(zip, 0);
    AppendLE32(zip, crc);
    AppendLE32(zip, compSz);
    AppendLE32(zip, uncompSz);
    AppendLE16(zip, nameLen);
    AppendLE16(zip, 0);
    zip.insert(zip.end(), entryName.begin(), entryName.end());
    zip.insert(zip.end(), compData.begin(), compData.end());

    // Central directory header
    const uint32_t cdOff = static_cast<uint32_t>(zip.size());
    AppendLE32(zip, 0x02014b50u);
    AppendLE16(zip, 20);
    AppendLE16(zip, 20);
    AppendLE16(zip, 0);
    AppendLE16(zip, method);
    AppendLE16(zip, 0);
    AppendLE16(zip, 0);
    AppendLE32(zip, crc);
    AppendLE32(zip, compSz);
    AppendLE32(zip, uncompSz);
    AppendLE16(zip, nameLen);
    AppendLE16(zip, 0);
    AppendLE16(zip, 0);
    AppendLE16(zip, 0);
    AppendLE16(zip, 0);
    AppendLE32(zip, 0);
    AppendLE32(zip, 0); // LFH offset = 0
    zip.insert(zip.end(), entryName.begin(), entryName.end());
    const uint32_t cdSz = static_cast<uint32_t>(zip.size()) - cdOff;

    // End of central directory
    AppendLE32(zip, 0x06054b50u);
    AppendLE16(zip, 0);
    AppendLE16(zip, 0);
    AppendLE16(zip, 1);
    AppendLE16(zip, 1);
    AppendLE32(zip, cdSz);
    AppendLE32(zip, cdOff);
    AppendLE16(zip, 0);
    return zip;
}

static void TestVectorExporters() {
    idlv::VectorScene scene;
    scene.outerPaths.push_back({{{0.0, 0.0}, {100.0, 0.0}, {100.0, 50.0}, {0.0, 50.0}, {0.0, 0.0}}});
    scene.innerPaths.push_back({{{20.0, 10.0}, {80.0, 10.0}}});
    scene.innerPaths.push_back({{{50.0, 10.0}, {50.0, 40.0}}});
    scene.ComputeBounds();

    CHECK(scene.hasBounds);
    CHECK(std::fabs(scene.minX - 0.0) < 1e-9);
    CHECK(std::fabs(scene.maxX - 100.0) < 1e-9);
    CHECK(std::fabs(scene.maxY - 50.0) < 1e-9);
    CHECK(scene.TotalSegments() == 6);

    idlv::VectorExportOptions opts;
    opts.outerWidthPx = 4.0f;
    opts.innerWidthPx = 1.0f;
    opts.transparentBg = false;
    opts.bgR = 255; opts.bgG = 255; opts.bgB = 255;

    std::string svg;
    CHECK(idlv::WriteVectorSVG(scene, opts, svg));
    CHECK(svg.find("<svg ") != std::string::npos);
    CHECK(svg.find("id=\"outer-silhouette\"") != std::string::npos);
    CHECK(svg.find("id=\"feature-edges\"") != std::string::npos);
    CHECK(svg.find("#FFFFFF") != std::string::npos);
    CHECK(svg.find("</svg>") != std::string::npos);

    std::string pdf;
    CHECK(idlv::WriteVectorPDF(scene, opts, pdf));
    CHECK(pdf.rfind("%PDF-1.4", 0) == 0);
    CHECK(pdf.find("xref\n0 5\n") != std::string::npos);
    CHECK(pdf.find("%%EOF") != std::string::npos);

    std::string dxf;
    CHECK(idlv::WriteVectorDXF(scene, opts, dxf));
    CHECK(dxf.find("AC1009") != std::string::npos);
    CHECK(dxf.find("OUTER_SILHOUETTE") != std::string::npos);
    CHECK(dxf.find("FEATURE_EDGES") != std::string::npos);
    CHECK(dxf.find("EOF") != std::string::npos);

    std::cout << "[PASS] Vector SVG/PDF/DXF exporters verified\n";
}

static void Test3MFParserAndZip() {
    const std::string xml = R"XML(<?xml version="1.0" encoding="UTF-8"?>
<model unit="centimeter" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">
  <resources>
    <basematerials id="1">
      <base name="OrangeShell" displaycolor="#F25C19" />
    </basematerials>
    <object id="2" name="Housing" type="model" pid="1" pindex="0">
      <mesh>
        <vertices>
          <vertex x="0" y="0" z="0" />
          <vertex x="1" y="0" z="0" />
          <vertex x="0" y="2" z="0" />
          <vertex x="0" y="0" z="3" />
        </vertices>
        <triangles>
          <triangle v1="0" v2="1" v3="2" />
          <triangle v1="0" v2="1" v3="3" />
          <triangle v1="1" v2="2" v3="3" />
          <triangle v1="2" v2="0" v3="3" />
        </triangles>
      </mesh>
    </object>
    <object id="3" name="AsmRoot" type="model">
      <components>
        <component objectid="2" transform="1 0 0 0 1 0 0 0 1 5 0 0" />
      </components>
    </object>
  </resources>
  <build>
    <item objectid="3" />
  </build>
</model>)XML";

    // Test both STORED (method 0) and DEFLATE (method 8) 3MF archives
    for (bool useDeflate : {false, true}) {
        auto zip = BuildSyntheticZip("3D/3dmodel.model", xml, useDeflate);
        std::vector<idlv::MeshPartData> parts;
        std::string err;
        CHECK(idlv::Load3MFFromMemory(zip.data(), zip.size(), parts, err));
        CHECK(parts.size() == 1);
        CHECK(parts[0].name == "Housing");
        CHECK(parts[0].hasColor);
        CHECK(parts[0].r == 0xF2 && parts[0].g == 0x5C && parts[0].b == 0x19);
        CHECK(parts[0].vertices.size() == 4);
        CHECK(parts[0].triangles.size() == 4);
        // Unit is centimeter (x10 mm) + translation +5 cm = +50 mm!
        CHECK(std::fabs(parts[0].vertices[0].x - 50.0) < 1e-6);
        CHECK(std::fabs(parts[0].vertices[1].x - 60.0) < 1e-6);
        CHECK(std::fabs(parts[0].vertices[2].y - 20.0) < 1e-6);
        CHECK(std::fabs(parts[0].vertices[3].z - 30.0) < 1e-6);
    }

    std::cout << "[PASS] 3MF ZIP (STORED + DEFLATE) & XML transform/unit/color parser verified\n";
}

static void TestSoftwareZBufferHLR() {
    // Front solid plate at z = +10 covering x in [-20, +20], y in [-20, +20]
    std::vector<idlv::MeshTri3d> tris = {
        {{-20, -20, 10}, { 20, -20, 10}, { 20,  20, 10}},
        {{-20, -20, 10}, { 20,  20, 10}, {-20,  20, 10}},
    };

    // 1. Fully occluded back edge at z = -10 inside [-10, +10]
    // 2. Thin-shell regression: internal bracket just 0.15% of zSpan behind front shell (z = +9.95 vs +10.0)
    // 3. Partially occluded long back edge at z = -10 spanning [-40, +40] (should split into 2 visible wings!)
    // 4. Visible front border edges on the front plate at z = +10
    std::vector<idlv::EdgeSeg3d> edges = {
        {{-10,   0, -10.0}, { 10,   0, -10.0}, false}, // deep hidden behind front plate
        {{-10,   5,  9.95}, { 10,   5,  9.95}, false}, // internal bracket right behind thin outer shell -> MUST be hidden!
        {{-40,   0, -10.0}, { 40,   0, -10.0}, false}, // left & right wings visible, middle hidden
        {{-20, -20,  10.0}, { 20, -20,  10.0}, true},  // front silhouette edge
        {{ 20, -20,  10.0}, { 20,  20,  10.0}, true},  // front silhouette edge
        {{ 20,  20,  10.0}, {-20,  20,  10.0}, true},  // front silhouette edge
        {{-20,  20,  10.0}, {-20, -20,  10.0}, true},  // front silhouette edge
    };

    for (bool persp : {false, true}) {
        idlv::CameraSnapshot cam;
        cam.eyeX = 0.0; cam.eyeY = 0.0; cam.eyeZ = 300.0;
        cam.cenX = 0.0; cam.cenY = 0.0; cam.cenZ = 0.0;
        cam.upX  = 0.0; cam.upY  = 1.0; cam.upZ  = 0.0;
        cam.isPerspective = persp;
        cam.focusDist = 300.0;

        idlv::VectorScene scene;
        int progressCalls = 0;
        double lastProg = -1.0;
        std::atomic<bool> cancelFlag{false};
        bool canceled = false;
        CHECK(idlv::BuildHiddenLineVectorFromMesh(
            tris, edges, cam, scene, 512,
            [&](double p, const wchar_t*) {
                ++progressCalls;
                CHECK(p >= lastProg - 1e-6);
                lastProg = p;
            },
            &cancelFlag, &canceled));
        CHECK(!canceled);
        CHECK(progressCalls >= 3);
        CHECK(!scene.outerPaths.empty());
        // The 4 connected outer edges of the square front plate should chain into 1 closed loop!
        CHECK(scene.outerPaths.size() == 1);
        CHECK(scene.outerPaths[0].pts.size() == 5);
        // Only the 2 visible wings of edge #3; both deep hidden edge #1 AND thin-shell bracket #2 are 100% culled!
        CHECK(scene.innerPaths.size() == 2);

        for (const auto& pl : scene.innerPaths) {
            CHECK(pl.pts.size() == 2);
            CHECK(std::fabs(0.5 * (pl.pts[0].x + pl.pts[1].x)) > 20.0);
            (void)pl;
        }

        std::string svg, pdf, dxf;
        idlv::VectorExportOptions opts;
        CHECK(idlv::WriteVectorSVG(scene, opts, svg));
        CHECK(idlv::WriteVectorPDF(scene, opts, pdf));
        CHECK(idlv::WriteVectorDXF(scene, opts, dxf));
        CHECK(svg.find("outer-silhouette") != std::string::npos);
        CHECK(svg.find(" Z\"") != std::string::npos);
        CHECK(svg.find("feature-edges") != std::string::npos);
        CHECK(dxf.find("OUTER_SILHOUETTE") != std::string::npos);
        CHECK(dxf.find("POLYLINE") != std::string::npos);
        CHECK(dxf.find("SEQEND") != std::string::npos);

        // Verify instant cancellation via atomic flag
        std::atomic<bool> preCancel{true};
        bool wasCanceled = false;
        idlv::VectorScene canceledScene;
        const bool okCancel = idlv::BuildHiddenLineVectorFromMesh(
            tris, edges, cam, canceledScene, 512, nullptr, &preCancel, &wasCanceled);
        CHECK(!okCancel);
        CHECK(wasCanceled);
        CHECK(canceledScene.Empty());
    }

    std::cout << "[PASS] Software Z-Buffer HLR (thin-shell occlusion, chaining, progress, cancel) verified\n";
}

static void TestPolylineOptimization() {
    // 1. 10 collinear segments (plus reversed duplicates) should collapse into 1 single 2-point line!
    std::vector<idlv::VectorPolyline> collinear;
    for (int i = 0; i < 10; ++i) {
        const double x0 = static_cast<double>(i) * 10.0;
        const double x1 = static_cast<double>(i + 1) * 10.0;
        collinear.push_back({{{x0, 5.0}, {x1, 5.0}}});
        collinear.push_back({{{x1, 5.0}, {x0, 5.0}}}); // exact reversed duplicate
    }
    idlv::OptimizeVectorPolylines(collinear, 0.05, 0.01);
    CHECK(collinear.size() == 1);
    CHECK(collinear[0].pts.size() == 2);
    const double minX = std::min(collinear[0].pts[0].x, collinear[0].pts[1].x);
    const double maxX = std::max(collinear[0].pts[0].x, collinear[0].pts[1].x);
    CHECK(std::fabs(minX - 0.0) < 1e-6);
    CHECK(std::fabs(maxX - 100.0) < 1e-6);
    (void)minX;
    (void)maxX;

    // 2. Closed square built from 8 scrambled half-edges should chain into 1 closed 5-point loop preserving corners!
    std::vector<idlv::VectorPolyline> square = {
        {{{0, 0}, {50, 0}}},
        {{{100, 50}, {100, 100}}},
        {{{50, 0}, {100, 0}}},
        {{{0, 100}, {0, 50}}},
        {{{100, 0}, {100, 50}}},
        {{{50, 100}, {0, 100}}},
        {{{100, 100}, {50, 100}}},
        {{{0, 50}, {0, 0}}},
    };
    idlv::OptimizeVectorPolylines(square, 0.05, 0.01);
    CHECK(square.size() == 1);
    CHECK(square[0].pts.size() == 5);
    CHECK(std::fabs(square[0].pts.front().x - square[0].pts.back().x) < 1e-6);
    CHECK(std::fabs(square[0].pts.front().y - square[0].pts.back().y) < 1e-6);

    std::cout << "[PASS] Polyline chaining, deduplication & Douglas-Peucker simplification verified\n";
}

static void TestSectionPlaneClipping() {
    // 40x40 square plate at z = 0 spanning x in [-20, +20], y in [-20, +20]
    std::vector<idlv::MeshTri3d> tris = {
        {{-20, -20, 0}, { 20, -20, 0}, { 20,  20, 0}},
        {{-20, -20, 0}, { 20,  20, 0}, {-20,  20, 0}},
    };
    std::vector<idlv::EdgeSeg3d> edges = {
        {{-20, -20, 0}, { 20, -20, 0}, true},
        {{ 20, -20, 0}, { 20,  20, 0}, true},
        {{ 20,  20, 0}, {-20,  20, 0}, true},
        {{-20,  20, 0}, {-20, -20, 0}, true},
    };

    idlv::CameraSnapshot cam;
    cam.eyeX = 0.0; cam.eyeY = 0.0; cam.eyeZ = 300.0;
    cam.cenX = 0.0; cam.cenY = 0.0; cam.cenZ = 0.0;
    cam.upX  = 0.0; cam.upY  = 1.0; cam.upZ  = 0.0;
    cam.isPerspective = false;
    cam.focusDist = 300.0;
    // Slice at x = 0, keeping x <= 0 (-1*x + 0 >= 0)
    cam.hasClipPlane = true;
    cam.clipNx = -1.0; cam.clipNy = 0.0; cam.clipNz = 0.0; cam.clipD = 0.0;

    idlv::VectorScene scene;
    CHECK(idlv::BuildHiddenLineVectorFromMesh(tris, edges, cam, scene, 512));
    CHECK(scene.hasBounds);
    // Clipped plate must span [-20, 0] in X and [-20, +20] in Y, including the fresh cut edge at x = 0!
    CHECK(std::fabs(scene.minX - (-20.0)) < 0.5);
    CHECK(std::fabs(scene.maxX - 0.0) < 0.5);
    CHECK(std::fabs(scene.minY - (-20.0)) < 0.5);
    CHECK(std::fabs(scene.maxY - 20.0) < 0.5);
    CHECK(scene.outerPaths.size() == 1);

    std::cout << "[PASS] Section half-space clipping & cut-contour vectorization verified\n";
}

int main() {
    TestVectorExporters();
    Test3MFParserAndZip();
    TestPolylineOptimization();
    TestSoftwareZBufferHLR();
    TestSectionPlaneClipping();
    std::cout << "ALL HEADLESS UNIT TESTS PASSED!\n";
    return 0;
}
