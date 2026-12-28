#include "vector_export.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

#ifndef IDLV_HEADLESS_TEST
#include <BRepAdaptor_Curve.hxx>
#include <BRepLib.hxx>
#include <BRep_Builder.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <GeomAbs_CurveType.hxx>
#include <HLRAlgo_Projector.hxx>
#include <HLRBRep_Algo.hxx>
#include <HLRBRep_HLRToShape.hxx>
#include <HLRBRep_PolyAlgo.hxx>
#include <HLRBRep_PolyHLRToShape.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#endif

namespace idlv {

void VectorScene::ComputeBounds() {
    double loX = std::numeric_limits<double>::max();
    double loY = std::numeric_limits<double>::max();
    double hiX = std::numeric_limits<double>::lowest();
    double hiY = std::numeric_limits<double>::lowest();
    bool any = false;

    auto scan = [&](const std::vector<VectorPolyline>& list) {
        for (const auto& pl : list) {
            for (const auto& p : pl.pts) {
                if (!std::isfinite(p.x) || !std::isfinite(p.y)) continue;
                if (p.x < loX) loX = p.x;
                if (p.y < loY) loY = p.y;
                if (p.x > hiX) hiX = p.x;
                if (p.y > hiY) hiY = p.y;
                any = true;
            }
        }
    };
    scan(outerPaths);
    scan(innerPaths);

    if (any) {
        minX = loX;
        minY = loY;
        maxX = hiX;
        maxY = hiY;
        hasBounds = true;
    } else {
        minX = minY = maxX = maxY = 0.0;
        hasBounds = false;
    }
}

size_t VectorScene::TotalSegments() const {
    size_t n = 0;
    for (const auto& pl : outerPaths) {
        if (pl.pts.size() >= 2) n += pl.pts.size() - 1;
    }
    for (const auto& pl : innerPaths) {
        if (pl.pts.size() >= 2) n += pl.pts.size() - 1;
    }
    return n;
}

static std::string FmtNum(double v, int prec = 3) {
    if (!std::isfinite(v) || std::fabs(v) < 1e-9) v = 0.0;
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(prec) << v;
    std::string s = oss.str();
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    if (s == "-0" || s.empty()) s = "0";
    return s;
}

static std::string HexRGB(uint8_t r, uint8_t g, uint8_t b) {
    static const char* kHex = "0123456789ABCDEF";
    std::string out = "#000000";
    out[1] = kHex[(r >> 4) & 0xF]; out[2] = kHex[r & 0xF];
    out[3] = kHex[(g >> 4) & 0xF]; out[4] = kHex[g & 0xF];
    out[5] = kHex[(b >> 4) & 0xF]; out[6] = kHex[b & 0xF];
    return out;
}

bool WriteVectorSVG(const VectorScene& scene, const VectorExportOptions& opts, std::string& outSvg) {
    outSvg.clear();
    if (scene.Empty()) return false;

    VectorScene tmp = scene;
    if (!tmp.hasBounds) tmp.ComputeBounds();
    if (!tmp.hasBounds) return false;

    const double spanX = std::max(1e-3, tmp.maxX - tmp.minX);
    const double spanY = std::max(1e-3, tmp.maxY - tmp.minY);
    const double margin = std::max(2.0, opts.marginMm);
    const double docW = std::max(40.0, opts.targetWidthMm);
    const double contentW = std::max(10.0, docW - margin * 2.0);
    const double scale = contentW / spanX;
    const double contentH = spanY * scale;
    const double docH = contentH + margin * 2.0;

    // Map user px line weights cleanly to crisp mm stroke widths in Illustrator / Figma
    const double outerMm = std::clamp(static_cast<double>(opts.outerWidthPx) * 0.18, 0.12, 2.5);
    const double innerMm = std::clamp(static_cast<double>(opts.innerWidthPx) * 0.18, 0.08, 1.8);

    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    oss << "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" "
        << "width=\"" << FmtNum(docW, 2) << "mm\" height=\"" << FmtNum(docH, 2) << "mm\" "
        << "viewBox=\"0 0 " << FmtNum(docW, 2) << " " << FmtNum(docH, 2) << "\">\n";
    oss << "  <title>ID LineViewer Vector Line-Art Export</title>\n";

    if (!opts.transparentBg) {
        oss << "  <rect width=\"100%\" height=\"100%\" fill=\""
            << HexRGB(opts.bgR, opts.bgG, opts.bgB) << "\"/>\n";
    }

    auto emitGroup = [&](const char* id, const std::vector<VectorPolyline>& paths, double strokeMm, const char* strokeCol) {
        if (paths.empty() || strokeMm <= 0.01) return;
        oss << "  <g id=\"" << id << "\" fill=\"none\" stroke=\"" << strokeCol
            << "\" stroke-width=\"" << FmtNum(strokeMm, 3)
            << "\" stroke-linecap=\"round\" stroke-linejoin=\"round\">\n";
        for (const auto& pl : paths) {
            if (pl.pts.size() < 2) continue;
            oss << "    <path d=\"";
            for (size_t i = 0; i < pl.pts.size(); ++i) {
                const double sx = margin + (pl.pts[i].x - tmp.minX) * scale;
                // Flip Y so +Y up in 3D maps to up in SVG
                const double sy = margin + (tmp.maxY - pl.pts[i].y) * scale;
                oss << (i == 0 ? 'M' : 'L') << FmtNum(sx, 3) << ' ' << FmtNum(sy, 3);
                if (i + 1 < pl.pts.size()) oss << ' ';
            }
            oss << "\"/>\n";
        }
        oss << "  </g>\n";
    };

    // Feature edges underneath, heavier outer silhouette cleanly on top
    emitGroup("feature-edges", tmp.innerPaths, innerMm, "#141416");
    emitGroup("outer-silhouette", tmp.outerPaths, outerMm, "#0E0E10");
    oss << "</svg>\n";

    outSvg = oss.str();
    return true;
}

bool WriteVectorPDF(const VectorScene& scene, const VectorExportOptions& opts, std::string& outPdf) {
    outPdf.clear();
    if (scene.Empty()) return false;

    VectorScene tmp = scene;
    if (!tmp.hasBounds) tmp.ComputeBounds();
    if (!tmp.hasBounds) return false;

    // PDF native unit is PostScript point: 1 mm = 72 / 25.4 pt
    constexpr double kPtPerMm = 72.0 / 25.4;
    const double spanX = std::max(1e-3, tmp.maxX - tmp.minX);
    const double spanY = std::max(1e-3, tmp.maxY - tmp.minY);
    const double marginMm = std::max(4.0, opts.marginMm);
    const double docWMm = std::max(40.0, opts.targetWidthMm);
    const double contentWMm = std::max(10.0, docWMm - marginMm * 2.0);
    const double scaleMm = contentWMm / spanX;
    const double docHMm = spanY * scaleMm + marginMm * 2.0;

    const double pageW = docWMm * kPtPerMm;
    const double pageH = docHMm * kPtPerMm;
    const double marginPt = marginMm * kPtPerMm;
    const double scalePt = scaleMm * kPtPerMm;

    const double outerPt = std::clamp(static_cast<double>(opts.outerWidthPx) * 0.50, 0.35, 7.0);
    const double innerPt = std::clamp(static_cast<double>(opts.innerWidthPx) * 0.50, 0.22, 5.0);

    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    // Round line cap (1 J) and round line join (1 j)
    stream << "1 J\n1 j\n";
    if (!opts.transparentBg) {
        stream << FmtNum(opts.bgR / 255.0, 4) << ' '
               << FmtNum(opts.bgG / 255.0, 4) << ' '
               << FmtNum(opts.bgB / 255.0, 4) << " rg\n"
               << "0 0 " << FmtNum(pageW, 2) << ' ' << FmtNum(pageH, 2) << " re f\n";
    }

    auto emitPdfLayer = [&](const std::vector<VectorPolyline>& paths, double lineW, double r, double g, double b) {
        if (paths.empty() || lineW <= 0.05) return;
        stream << FmtNum(r, 3) << ' ' << FmtNum(g, 3) << ' ' << FmtNum(b, 3) << " RG\n";
        stream << FmtNum(lineW, 3) << " w\n";
        for (const auto& pl : paths) {
            if (pl.pts.size() < 2) continue;
            for (size_t i = 0; i < pl.pts.size(); ++i) {
                const double px = marginPt + (pl.pts[i].x - tmp.minX) * scalePt;
                // PDF native origin is bottom-left (+Y is already UP!)
                const double py = marginPt + (pl.pts[i].y - tmp.minY) * scalePt;
                stream << FmtNum(px, 3) << ' ' << FmtNum(py, 3) << (i == 0 ? " m\n" : " l\n");
            }
            stream << "S\n";
        }
    };

    emitPdfLayer(tmp.innerPaths, innerPt, 0.08, 0.08, 0.09);
    emitPdfLayer(tmp.outerPaths, outerPt, 0.05, 0.05, 0.06);

    const std::string contentStr = stream.str();

    // Assemble standard PDF 1.4 document with exact byte offsets in xref table
    std::string pdf;
    pdf.reserve(contentStr.size() + 1024);
    pdf += "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n";

    std::vector<size_t> offsets;
    offsets.push_back(0); // Object 0 (free)

    auto appendObj = [&](const std::string& body) {
        offsets.push_back(pdf.size());
        const size_t objNum = offsets.size() - 1;
        pdf += std::to_string(objNum) + " 0 obj\n" + body + "\nendobj\n";
    };

    appendObj("<< /Type /Catalog /Pages 2 0 R >>");
    appendObj("<< /Type /Pages /Kids [3 0 R] /Count 1 >>");
    {
        std::ostringstream pageObj;
        pageObj.imbue(std::locale::classic());
        pageObj << "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 "
                << FmtNum(pageW, 2) << ' ' << FmtNum(pageH, 2)
                << "] /Contents 4 0 R /Resources << >> >>";
        appendObj(pageObj.str());
    }
    appendObj("<< /Length " + std::to_string(contentStr.size()) + " >>\nstream\n" + contentStr + "endstream");

    const size_t xrefPos = pdf.size();
    pdf += "xref\n0 " + std::to_string(offsets.size()) + "\n";
    pdf += "0000000000 65535 f \n";
    for (size_t i = 1; i < offsets.size(); ++i) {
        std::ostringstream row;
        row.imbue(std::locale::classic());
        row << std::setw(10) << std::setfill('0') << offsets[i] << " 00000 n \n";
        pdf += row.str();
    }

    pdf += "trailer\n<< /Size " + std::to_string(offsets.size()) + " /Root 1 0 R >>\n";
    pdf += "startxref\n" + std::to_string(xrefPos) + "\n%%EOF\n";

    outPdf = std::move(pdf);
    return true;
}

bool WriteVectorDXF(const VectorScene& scene, const VectorExportOptions& /*opts*/, std::string& outDxf) {
    outDxf.clear();
    if (scene.Empty()) return false;

    VectorScene tmp = scene;
    if (!tmp.hasBounds) tmp.ComputeBounds();
    if (!tmp.hasBounds) return false;

    // Classic AutoCAD R12 (AC1009) ASCII DXF in real-world millimeters (universally supported by
    // AutoCAD, Creo, SolidWorks, Rhino, Illustrator, laser cutters, and QCAD!)
    std::ostringstream oss;
    oss.imbue(std::locale::classic());

    // HEADER section
    oss << "0\nSECTION\n2\nHEADER\n"
        << "9\n$ACADVER\n1\nAC1009\n"
        << "9\n$INSUNITS\n70\n4\n" // 4 = Millimeters
        << "9\n$EXTMIN\n10\n" << FmtNum(0.0, 4) << "\n20\n" << FmtNum(0.0, 4) << "\n30\n0\n"
        << "9\n$EXTMAX\n10\n" << FmtNum(tmp.maxX - tmp.minX, 4) << "\n20\n" << FmtNum(tmp.maxY - tmp.minY, 4) << "\n30\n0\n"
        << "0\nENDSEC\n";

    // TABLES section (Layer table: OUTER_SILHOUETTE + FEATURE_EDGES)
    oss << "0\nSECTION\n2\nTABLES\n"
        << "0\nTABLE\n2\nLTYPE\n70\n1\n"
        << "0\nLTYPE\n2\nCONTINUOUS\n70\n0\n3\nSolid line\n72\n65\n73\n0\n40\n0.0\n"
        << "0\nENDTAB\n"
        << "0\nTABLE\n2\nLAYER\n70\n2\n"
        << "0\nLAYER\n2\nOUTER_SILHOUETTE\n70\n0\n62\n7\n6\nCONTINUOUS\n"
        << "0\nLAYER\n2\nFEATURE_EDGES\n70\n0\n62\n8\n6\nCONTINUOUS\n"
        << "0\nENDTAB\n"
        << "0\nENDSEC\n";

    // ENTITIES section (shifted so bottom-left starts cleanly at (0, 0) in exact mm scale)
    oss << "0\nSECTION\n2\nENTITIES\n";
    auto emitDxfLayer = [&](const char* layerName, const std::vector<VectorPolyline>& paths) {
        for (const auto& pl : paths) {
            if (pl.pts.size() < 2) continue;
            for (size_t i = 0; i + 1 < pl.pts.size(); ++i) {
                const double x1 = pl.pts[i].x - tmp.minX;
                const double y1 = pl.pts[i].y - tmp.minY;
                const double x2 = pl.pts[i + 1].x - tmp.minX;
                const double y2 = pl.pts[i + 1].y - tmp.minY;
                const double dx = x2 - x1;
                const double dy = y2 - y1;
                if (dx * dx + dy * dy < 1e-10) continue;
                oss << "0\nLINE\n8\n" << layerName << "\n"
                    << "10\n" << FmtNum(x1, 4) << "\n20\n" << FmtNum(y1, 4) << "\n30\n0\n"
                    << "11\n" << FmtNum(x2, 4) << "\n21\n" << FmtNum(y2, 4) << "\n31\n0\n";
            }
        }
    };

    emitDxfLayer("FEATURE_EDGES", tmp.innerPaths);
    emitDxfLayer("OUTER_SILHOUETTE", tmp.outerPaths);
    oss << "0\nENDSEC\n0\nEOF\n";

    outDxf = oss.str();
    return true;
}

bool SaveVectorToFile(
    const std::wstring& wpath,
    VectorExportFormat fmt,
    const VectorScene& scene,
    const VectorExportOptions& opts,
    std::wstring& outError)
{
    outError.clear();
    std::string payload;
    bool okGen = false;
    switch (fmt) {
        case VectorExportFormat::SVG: okGen = WriteVectorSVG(scene, opts, payload); break;
        case VectorExportFormat::PDF: okGen = WriteVectorPDF(scene, opts, payload); break;
        case VectorExportFormat::DXF: okGen = WriteVectorDXF(scene, opts, payload); break;
    }
    if (!okGen || payload.empty()) {
        outError = L"目前視角未偵測到可匯出的向量線段。";
        return false;
    }

    std::ofstream ofs(std::filesystem::path(wpath), std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        outError = L"無法寫入檔案，請確認資料夾權限或檔案未被其他程式鎖定。";
        return false;
    }
    ofs.write(payload.data(), static_cast<std::streamsize>(payload.size()));
    ofs.flush();
    if (!ofs.good()) {
        outError = L"寫入向量檔案過程發生 I/O 錯誤。";
        return false;
    }
    return true;
}

#ifndef IDLV_HEADLESS_TEST

CameraSnapshot CaptureCameraSnapshot(const Handle(Graphic3d_Camera)& cam) {
    CameraSnapshot s;
    if (cam.IsNull()) return s;
    const gp_Pnt eye = cam->Eye();
    const gp_Pnt cen = cam->Center();
    const gp_Dir up  = cam->OrthogonalizedUp();
    s.eyeX = eye.X(); s.eyeY = eye.Y(); s.eyeZ = eye.Z();
    s.cenX = cen.X(); s.cenY = cen.Y(); s.cenZ = cen.Z();
    s.upX  = up.X();  s.upY  = up.Y();  s.upZ  = up.Z();
    s.isPerspective = !cam->IsOrthographic();
    s.focusDist = std::max(1.0, eye.Distance(cen));
    return s;
}

static void DiscretizeCompoundToPolylines(
    const TopoDS_Shape& comp,
    double deflection,
    std::vector<VectorPolyline>& outPaths)
{
    if (comp.IsNull()) return;
    BRepLib::BuildCurves3d(comp);

    for (TopExp_Explorer exp(comp, TopAbs_EDGE); exp.More(); exp.Next()) {
        const TopoDS_Edge& e = TopoDS::Edge(exp.Current());
        if (e.IsNull()) continue;
        try {
            BRepAdaptor_Curve c(e);
            const double u0 = c.FirstParameter();
            const double u1 = c.LastParameter();
            if (!std::isfinite(u0) || !std::isfinite(u1) || std::fabs(u1 - u0) < 1e-9) continue;

            VectorPolyline pl;
            if (c.GetType() == GeomAbs_Line) {
                gp_Pnt p0 = c.Value(u0);
                gp_Pnt p1 = c.Value(u1);
                if (p0.Distance(p1) > 1e-6) {
                    pl.pts.push_back({p0.X(), p0.Y()});
                    pl.pts.push_back({p1.X(), p1.Y()});
                }
            } else {
                GCPnts_QuasiUniformDeflection disc(c, deflection, u0, u1);
                if (disc.IsDone() && disc.NbPoints() >= 2) {
                    const int np = disc.NbPoints();
                    pl.pts.reserve(static_cast<size_t>(np));
                    for (int i = 1; i <= np; ++i) {
                        gp_Pnt p = disc.Value(i);
                        if (std::isfinite(p.X()) && std::isfinite(p.Y())) {
                            pl.pts.push_back({p.X(), p.Y()});
                        }
                    }
                } else {
                    constexpr int kFallbackN = 16;
                    pl.pts.reserve(kFallbackN + 1);
                    for (int i = 0; i <= kFallbackN; ++i) {
                        const double u = u0 + (u1 - u0) * (static_cast<double>(i) / kFallbackN);
                        gp_Pnt p = c.Value(u);
                        if (std::isfinite(p.X()) && std::isfinite(p.Y())) {
                            pl.pts.push_back({p.X(), p.Y()});
                        }
                    }
                }
            }

            if (pl.pts.size() >= 2) {
                outPaths.push_back(std::move(pl));
            }
        } catch (...) {
            // Skip any malformed projected edge safely
        }
    }
}

bool ExtractVectorSceneHLR(
    const std::vector<TopoDS_Shape>& visibleShapes,
    const CameraSnapshot& camSnap,
    bool preferPolyAlgo,
    VectorScene& outScene,
    std::wstring& outError)
{
    outScene = VectorScene{};
    outError.clear();

    if (visibleShapes.empty()) {
        outError = L"畫面上目前沒有顯示任何零件。";
        return false;
    }

    // Build HLRAlgo_Projector aligned identically to the active 3D viewport camera
    gp_Pnt eye(camSnap.eyeX, camSnap.eyeY, camSnap.eyeZ);
    gp_Pnt cen(camSnap.cenX, camSnap.cenY, camSnap.cenZ);
    gp_Vec vEye(cen, eye);
    if (vEye.Magnitude() < 1e-6) {
        vEye = gp_Vec(0.0, 0.0, 1.0);
    }
    gp_Dir viewDir(vEye);
    gp_Vec vUp(camSnap.upX, camSnap.upY, camSnap.upZ);
    if (vUp.Magnitude() < 1e-6 || vUp.Crossed(vEye).Magnitude() < 1e-6) {
        vUp = (std::fabs(viewDir.Z()) < 0.9) ? gp_Vec(0.0, 0.0, 1.0) : gp_Vec(0.0, 1.0, 0.0);
    }
    gp_Dir rightDir(vUp.Crossed(gp_Vec(viewDir)));
    gp_Ax2 cs(cen, viewDir, rightDir);
    HLRAlgo_Projector proj = camSnap.isPerspective
                                 ? HLRAlgo_Projector(cs, std::max(1.0, camSnap.focusDist))
                                 : HLRAlgo_Projector(cs);

    // Combine visible shapes into a single compound for unified occlusion / hidden-line removal
    BRep_Builder builder;
    TopoDS_Compound sceneComp;
    builder.MakeCompound(sceneComp);
    int added = 0;
    for (const auto& s : visibleShapes) {
        if (!s.IsNull()) {
            builder.Add(sceneComp, s);
            ++added;
        }
    }
    if (added == 0) {
        outError = L"畫面上目前沒有可匯出的 3D 幾何。";
        return false;
    }

    // Adaptive chordal deflection based on model scale
    const double defl = std::clamp(camSnap.focusDist * 0.00045, 0.015, 0.25);

    auto runPolyHlr = [&]() -> bool {
        try {
            Handle(HLRBRep_PolyAlgo) polyAlgo = new HLRBRep_PolyAlgo();
            polyAlgo->Load(sceneComp);
            polyAlgo->Projector(proj);
            polyAlgo->Update();

            HLRBRep_PolyHLRToShape hlrToShape;
            hlrToShape.Update(polyAlgo);

            DiscretizeCompoundToPolylines(hlrToShape.OutLineVCompound(), defl, outScene.outerPaths);
            DiscretizeCompoundToPolylines(hlrToShape.VCompound(), defl, outScene.innerPaths);
            DiscretizeCompoundToPolylines(hlrToShape.Rg1LineVCompound(), defl, outScene.innerPaths);
            outScene.ComputeBounds();
            return !outScene.Empty();
        } catch (...) {
            return false;
        }
    };

    auto runExactHlr = [&]() -> bool {
        try {
            Handle(HLRBRep_Algo) hlr = new HLRBRep_Algo();
            hlr->Add(sceneComp);
            hlr->Projector(proj);
            hlr->Update();
            hlr->Hide();

            HLRBRep_HLRToShape hlrToShape(hlr);
            DiscretizeCompoundToPolylines(hlrToShape.OutLineVCompound(), defl, outScene.outerPaths);
            DiscretizeCompoundToPolylines(hlrToShape.VCompound(), defl, outScene.innerPaths);
            DiscretizeCompoundToPolylines(hlrToShape.Rg1LineVCompound(), defl, outScene.innerPaths);
            outScene.ComputeBounds();
            return !outScene.Empty();
        } catch (...) {
            return false;
        }
    };

    bool ok = false;
    if (preferPolyAlgo) {
        ok = runPolyHlr();
        if (!ok) ok = runExactHlr();
    } else {
        ok = runExactHlr();
        if (!ok) ok = runPolyHlr();
    }

    if (!ok) {
        outError = L"隱藏線向量運算未產生有效線段（模型可能為純網格或曲面退化）。";
        return false;
    }
    return true;
}

#endif // !IDLV_HEADLESS_TEST

} // namespace idlv
