#include "mesh_3mf.h"
#include "vector_export.h"

#include <zlib.h>

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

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
        assert(rc == Z_OK);
        compData.resize(payload.size() + 64);
        zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(payload.data()));
        zs.avail_in = static_cast<uInt>(payload.size());
        zs.next_out = compData.data();
        zs.avail_out = static_cast<uInt>(compData.size());
        rc = ::deflate(&zs, Z_FINISH);
        assert(rc == Z_STREAM_END);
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

    assert(scene.hasBounds);
    assert(std::fabs(scene.minX - 0.0) < 1e-9);
    assert(std::fabs(scene.maxX - 100.0) < 1e-9);
    assert(std::fabs(scene.maxY - 50.0) < 1e-9);
    assert(scene.TotalSegments() == 6);

    idlv::VectorExportOptions opts;
    opts.outerWidthPx = 4.0f;
    opts.innerWidthPx = 1.0f;
    opts.transparentBg = false;
    opts.bgR = 255; opts.bgG = 255; opts.bgB = 255;

    std::string svg;
    assert(idlv::WriteVectorSVG(scene, opts, svg));
    assert(svg.find("<svg ") != std::string::npos);
    assert(svg.find("id=\"outer-silhouette\"") != std::string::npos);
    assert(svg.find("id=\"feature-edges\"") != std::string::npos);
    assert(svg.find("#FFFFFF") != std::string::npos);
    assert(svg.find("</svg>") != std::string::npos);

    std::string pdf;
    assert(idlv::WriteVectorPDF(scene, opts, pdf));
    assert(pdf.rfind("%PDF-1.4", 0) == 0);
    assert(pdf.find("xref\n0 5\n") != std::string::npos);
    assert(pdf.find("%%EOF") != std::string::npos);

    std::string dxf;
    assert(idlv::WriteVectorDXF(scene, opts, dxf));
    assert(dxf.find("AC1009") != std::string::npos);
    assert(dxf.find("OUTER_SILHOUETTE") != std::string::npos);
    assert(dxf.find("FEATURE_EDGES") != std::string::npos);
    assert(dxf.find("EOF") != std::string::npos);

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
        assert(idlv::Load3MFFromMemory(zip.data(), zip.size(), parts, err));
        assert(parts.size() == 1);
        assert(parts[0].name == "Housing");
        assert(parts[0].hasColor);
        assert(parts[0].r == 0xF2 && parts[0].g == 0x5C && parts[0].b == 0x19);
        assert(parts[0].vertices.size() == 4);
        assert(parts[0].triangles.size() == 4);
        // Unit is centimeter (x10 mm) + translation +5 cm = +50 mm!
        assert(std::fabs(parts[0].vertices[0].x - 50.0) < 1e-6);
        assert(std::fabs(parts[0].vertices[1].x - 60.0) < 1e-6);
        assert(std::fabs(parts[0].vertices[2].y - 20.0) < 1e-6);
        assert(std::fabs(parts[0].vertices[3].z - 30.0) < 1e-6);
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
        assert(idlv::BuildHiddenLineVectorFromMesh(tris, edges, cam, scene, 512));
        assert(!scene.outerPaths.empty());
        // Only the 2 visible wings of edge #3; both deep hidden edge #1 AND thin-shell bracket #2 are 100% culled!
        assert(scene.innerPaths.size() == 2);

        for (const auto& pl : scene.innerPaths) {
            assert(pl.pts.size() == 2);
            assert(std::fabs(0.5 * (pl.pts[0].x + pl.pts[1].x)) > 20.0);
            (void)pl;
        }

        std::string svg, pdf, dxf;
        idlv::VectorExportOptions opts;
        assert(idlv::WriteVectorSVG(scene, opts, svg));
        assert(idlv::WriteVectorPDF(scene, opts, pdf));
        assert(idlv::WriteVectorDXF(scene, opts, dxf));
        assert(svg.find("outer-silhouette") != std::string::npos);
        assert(svg.find("feature-edges") != std::string::npos);
        assert(dxf.find("OUTER_SILHOUETTE") != std::string::npos);
    }

    std::cout << "[PASS] Software Z-Buffer HLR (thin-shell occlusion, split edges, ortho+persp) verified\n";
}

int main() {
    TestVectorExporters();
    Test3MFParserAndZip();
    TestSoftwareZBufferHLR();
    std::cout << "ALL HEADLESS UNIT TESTS PASSED!\n";
    return 0;
}
