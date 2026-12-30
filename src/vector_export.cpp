#include "vector_export.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <unordered_map>

#ifndef IDLV_HEADLESS_TEST
#include <BRepAdaptor_Curve.hxx>
#include <BRepLib.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <GeomAbs_CurveType.hxx>
#include <HLRAlgo_BiPoint.hxx>
#include <HLRAlgo_EdgeIterator.hxx>
#include <HLRAlgo_EdgeStatus.hxx>
#include <HLRAlgo_Projector.hxx>
#include <HLRBRep_Algo.hxx>
#include <HLRBRep_HLRToShape.hxx>
#include <HLRBRep_PolyAlgo.hxx>
#include <Poly_Polygon3D.hxx>
#include <Poly_PolygonOnTriangulation.hxx>
#include <Poly_Triangulation.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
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

static double PointToSegmentDistSq(const Vec2d& p, const Vec2d& a, const Vec2d& b) {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double len2 = dx * dx + dy * dy;
    if (len2 <= 1e-18) {
        const double ex = p.x - a.x;
        const double ey = p.y - a.y;
        return ex * ex + ey * ey;
    }
    const double t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0, 1.0);
    const double projX = a.x + t * dx;
    const double projY = a.y + t * dy;
    const double ex = p.x - projX;
    const double ey = p.y - projY;
    return ex * ex + ey * ey;
}

static void SimplifyOpenRDP(const std::vector<Vec2d>& inPts, double eps, std::vector<Vec2d>& outPts) {
    outPts.clear();
    if (inPts.size() <= 2 || eps <= 0.0) {
        outPts = inPts;
        return;
    }
    const size_t n = inPts.size();
    const double eps2 = eps * eps;
    std::vector<uint8_t> keep(n, 0);
    keep[0] = 1;
    keep[n - 1] = 1;

    std::vector<std::pair<size_t, size_t>> stack;
    stack.reserve(64);
    stack.push_back({0, n - 1});

    while (!stack.empty()) {
        const auto [lo, hi] = stack.back();
        stack.pop_back();
        if (hi <= lo + 1) continue;

        double maxD2 = -1.0;
        size_t maxIdx = lo;
        const Vec2d& a = inPts[lo];
        const Vec2d& b = inPts[hi];
        for (size_t i = lo + 1; i < hi; ++i) {
            const double d2 = PointToSegmentDistSq(inPts[i], a, b);
            if (d2 > maxD2) {
                maxD2 = d2;
                maxIdx = i;
            }
        }
        if (maxD2 > eps2 && maxIdx > lo && maxIdx < hi) {
            keep[maxIdx] = 1;
            stack.push_back({lo, maxIdx});
            stack.push_back({maxIdx, hi});
        }
    }

    outPts.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        if (keep[i]) outPts.push_back(inPts[i]);
    }
}

void OptimizeVectorPolylines(
    std::vector<VectorPolyline>& paths,
    double snapTol,
    double simplifyEps)
{
    if (paths.empty()) return;

    const double tol = std::max(snapTol, 1e-6);
    const double tol2 = tol * tol;
    const double minStep2 = (tol * 0.25) * (tol * 0.25);

    // 1. Clean consecutive duplicates and deduplicate identical/reversed 2-point segments
    struct SegKey {
        int64_t x0, y0, x1, y1;
        bool operator==(const SegKey& o) const {
            return x0 == o.x0 && y0 == o.y0 && x1 == o.x1 && y1 == o.y1;
        }
    };
    struct SegKeyHash {
        size_t operator()(const SegKey& k) const {
            size_t h = static_cast<size_t>(k.x0) * 73856093u;
            h ^= static_cast<size_t>(k.y0) * 19349663u;
            h ^= static_cast<size_t>(k.x1) * 83492791u;
            h ^= static_cast<size_t>(k.y1) * 2654435761u;
            return h;
        }
    };

    const double invQ = 1.0 / tol;
    auto quant = [invQ](double v) -> int64_t {
        return static_cast<int64_t>(std::llround(v * invQ));
    };

    std::unordered_map<SegKey, uint8_t, SegKeyHash> seenSegs;
    seenSegs.reserve(paths.size());

    std::vector<VectorPolyline> cleaned;
    cleaned.reserve(paths.size());

    for (const auto& rawPl : paths) {
        if (rawPl.pts.size() < 2) continue;
        VectorPolyline pl;
        pl.pts.reserve(rawPl.pts.size());
        for (const auto& p : rawPl.pts) {
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) continue;
            if (!pl.pts.empty()) {
                const double dx = p.x - pl.pts.back().x;
                const double dy = p.y - pl.pts.back().y;
                if (dx * dx + dy * dy <= minStep2) continue;
            }
            pl.pts.push_back(p);
        }
        if (pl.pts.size() < 2) continue;

        if (pl.pts.size() == 2) {
            int64_t ax = quant(pl.pts[0].x), ay = quant(pl.pts[0].y);
            int64_t bx = quant(pl.pts[1].x), by = quant(pl.pts[1].y);
            if (ax == bx && ay == by) continue;
            if (ax > bx || (ax == bx && ay > by)) {
                std::swap(ax, bx);
                std::swap(ay, by);
            }
            SegKey key{ax, ay, bx, by};
            if (!seenSegs.emplace(key, 1).second) continue; // Duplicate or reversed segment
        }
        cleaned.push_back(std::move(pl));
    }

    if (cleaned.empty()) {
        paths.clear();
        return;
    }

    // 2. Spatial-hashed greedy endpoint chaining (angle-continuity preferring at junctions)
    struct CellKey {
        int64_t cx, cy;
        bool operator==(const CellKey& o) const { return cx == o.cx && cy == o.cy; }
    };
    struct CellKeyHash {
        size_t operator()(const CellKey& k) const {
            return (static_cast<size_t>(k.cx) * 73856093u) ^ (static_cast<size_t>(k.cy) * 19349663u);
        }
    };
    struct EndpointRef {
        size_t polyIdx = 0;
        bool isBack = false;
    };

    const double cellSize = std::max(tol * 2.0, 1e-5);
    const double invCell = 1.0 / cellSize;
    auto toCell = [invCell](const Vec2d& p) -> CellKey {
        return {
            static_cast<int64_t>(std::floor(p.x * invCell)),
            static_cast<int64_t>(std::floor(p.y * invCell))
        };
    };

    std::unordered_map<CellKey, std::vector<EndpointRef>, CellKeyHash> grid;
    grid.reserve(cleaned.size() * 2);
    for (size_t i = 0; i < cleaned.size(); ++i) {
        grid[toCell(cleaned[i].pts.front())].push_back({i, false});
        grid[toCell(cleaned[i].pts.back())].push_back({i, true});
    }

    auto unitDir = [](const Vec2d& from, const Vec2d& to) -> Vec2d {
        const double dx = to.x - from.x;
        const double dy = to.y - from.y;
        const double m = std::hypot(dx, dy);
        return (m > 1e-12) ? Vec2d{dx / m, dy / m} : Vec2d{0.0, 0.0};
    };

    std::vector<uint8_t> used(cleaned.size(), 0);
    std::vector<VectorPolyline> chained;
    chained.reserve(cleaned.size() / 2 + 1);

    auto findBestNext = [&](const Vec2d& endPt, const Vec2d& curDir, size_t& outIdx, bool& outReverse) -> bool {
        const CellKey base = toCell(endPt);
        bool found = false;
        double bestScore = -1e18;
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                auto it = grid.find({base.cx + dx, base.cy + dy});
                if (it == grid.end()) continue;
                for (const auto& ref : it->second) {
                    if (used[ref.polyIdx]) continue;
                    const auto& cand = cleaned[ref.polyIdx].pts;
                    const Vec2d& matchPt = ref.isBack ? cand.back() : cand.front();
                    const double ex = matchPt.x - endPt.x;
                    const double ey = matchPt.y - endPt.y;
                    const double d2 = ex * ex + ey * ey;
                    if (d2 > tol2) continue;

                    const Vec2d& nextPt = ref.isBack ? cand[cand.size() - 2] : cand[1];
                    const Vec2d outDir = unitDir(matchPt, nextPt);
                    const double align = curDir.x * outDir.x + curDir.y * outDir.y;
                    // Strongly prefer smooth tangent continuation, tie-break by exact coincidence
                    const double score = align - 0.15 * (d2 / tol2);
                    if (!found || score > bestScore) {
                        found = true;
                        bestScore = score;
                        outIdx = ref.polyIdx;
                        outReverse = ref.isBack;
                    }
                }
            }
        }
        return found;
    };

    auto extendTail = [&](std::vector<Vec2d>& pts) {
        while (pts.size() >= 2) {
            const Vec2d& tail = pts.back();
            const Vec2d& prev = pts[pts.size() - 2];
            const Vec2d dir = unitDir(prev, tail);
            size_t nextIdx = 0;
            bool needRev = false;
            if (!findBestNext(tail, dir, nextIdx, needRev)) break;

            used[nextIdx] = 1;
            const auto& src = cleaned[nextIdx].pts;
            if (!needRev) {
                pts.insert(pts.end(), src.begin() + 1, src.end());
            } else {
                for (size_t k = src.size() - 1; k > 0; --k) {
                    pts.push_back(src[k - 1]);
                }
            }

            // Stop extending once we cleanly close a loop!
            if (pts.size() >= 4) {
                const double cx = pts.back().x - pts.front().x;
                const double cy = pts.back().y - pts.front().y;
                if (cx * cx + cy * cy <= tol2) {
                    pts.back() = pts.front();
                    break;
                }
            }
        }
    };

    for (size_t i = 0; i < cleaned.size(); ++i) {
        if (used[i]) continue;
        used[i] = 1;
        std::vector<Vec2d> pts = cleaned[i].pts;

        // Extend forward from tail
        extendTail(pts);

        // If not already closed, reverse and extend from original head as well!
        bool isClosed = false;
        if (pts.size() >= 4) {
            const double cx = pts.back().x - pts.front().x;
            const double cy = pts.back().y - pts.front().y;
            if (cx * cx + cy * cy <= tol2) {
                pts.back() = pts.front();
                isClosed = true;
            }
        }
        if (!isClosed) {
            std::reverse(pts.begin(), pts.end());
            extendTail(pts);
            if (pts.size() >= 4) {
                const double cx = pts.back().x - pts.front().x;
                const double cy = pts.back().y - pts.front().y;
                if (cx * cx + cy * cy <= tol2) {
                    pts.back() = pts.front();
                    isClosed = true;
                }
            }
        }

        // 3. Ramer-Douglas-Peucker collinear simplification (preserving corners & closed loops!)
        if (simplifyEps > 0.0 && pts.size() > 2) {
            if (isClosed && pts.size() >= 4) {
                // Split closed loop at the vertex farthest from pts[0] so corners never collapse
                size_t splitIdx = 1;
                double maxDist2 = -1.0;
                for (size_t k = 1; k + 1 < pts.size(); ++k) {
                    const double dx = pts[k].x - pts[0].x;
                    const double dy = pts[k].y - pts[0].y;
                    const double d2 = dx * dx + dy * dy;
                    if (d2 > maxDist2) {
                        maxDist2 = d2;
                        splitIdx = k;
                    }
                }
                std::vector<Vec2d> halfA(pts.begin(), pts.begin() + static_cast<ptrdiff_t>(splitIdx + 1));
                std::vector<Vec2d> halfB(pts.begin() + static_cast<ptrdiff_t>(splitIdx), pts.end());
                std::vector<Vec2d> simpA, simpB;
                SimplifyOpenRDP(halfA, simplifyEps, simpA);
                SimplifyOpenRDP(halfB, simplifyEps, simpB);
                pts.clear();
                pts.reserve(simpA.size() + simpB.size());
                pts.insert(pts.end(), simpA.begin(), simpA.end());
                if (simpB.size() > 1) {
                    pts.insert(pts.end(), simpB.begin() + 1, simpB.end());
                }
            } else {
                std::vector<Vec2d> simp;
                SimplifyOpenRDP(pts, simplifyEps, simp);
                pts = std::move(simp);
            }
        }

        if (pts.size() >= 2) {
            chained.push_back(VectorPolyline{std::move(pts)});
        }
    }

    paths = std::move(chained);
}

void VectorScene::Optimize(double snapTol, double simplifyEps) {
    ComputeBounds();
    if (!hasBounds) return;
    const double span = std::max(1e-3, std::max(maxX - minX, maxY - minY));
    const double actualSnap = (snapTol > 0.0) ? snapTol : std::max(span * 0.00045, 1e-4);
    const double actualEps  = (simplifyEps >= 0.0) ? simplifyEps : std::max(span * 0.00018, 1e-5);
    OptimizeVectorPolylines(outerPaths, actualSnap, actualEps);
    OptimizeVectorPolylines(innerPaths, actualSnap, actualEps);
    ComputeBounds();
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

    auto isClosedPoly = [](const VectorPolyline& pl) -> bool {
        if (pl.pts.size() < 4) return false;
        const double dx = pl.pts.back().x - pl.pts.front().x;
        const double dy = pl.pts.back().y - pl.pts.front().y;
        return (dx * dx + dy * dy) <= 1e-10;
    };

    auto emitGroup = [&](const char* id, const std::vector<VectorPolyline>& paths, double strokeMm, const char* strokeCol) {
        if (paths.empty() || strokeMm <= 0.01) return;
        oss << "  <g id=\"" << id << "\" fill=\"none\" stroke=\"" << strokeCol
            << "\" stroke-width=\"" << FmtNum(strokeMm, 3)
            << "\" stroke-linecap=\"round\" stroke-linejoin=\"round\">\n";
        for (const auto& pl : paths) {
            if (pl.pts.size() < 2) continue;
            const bool closed = isClosedPoly(pl);
            const size_t emitCount = closed ? (pl.pts.size() - 1) : pl.pts.size();
            oss << "    <path d=\"";
            for (size_t i = 0; i < emitCount; ++i) {
                const double sx = margin + (pl.pts[i].x - tmp.minX) * scale;
                // Flip Y so +Y up in 3D maps to up in SVG
                const double sy = margin + (tmp.maxY - pl.pts[i].y) * scale;
                oss << (i == 0 ? 'M' : 'L') << FmtNum(sx, 3) << ' ' << FmtNum(sy, 3);
                if (i + 1 < emitCount) oss << ' ';
            }
            if (closed) oss << " Z";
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
            bool closed = false;
            if (pl.pts.size() >= 4) {
                const double dx = pl.pts.back().x - pl.pts.front().x;
                const double dy = pl.pts.back().y - pl.pts.front().y;
                closed = (dx * dx + dy * dy) <= 1e-10;
            }
            const size_t emitCount = closed ? (pl.pts.size() - 1) : pl.pts.size();
            for (size_t i = 0; i < emitCount; ++i) {
                const double px = marginPt + (pl.pts[i].x - tmp.minX) * scalePt;
                // PDF native origin is bottom-left (+Y is already UP!)
                const double py = marginPt + (pl.pts[i].y - tmp.minY) * scalePt;
                stream << FmtNum(px, 3) << ' ' << FmtNum(py, 3) << (i == 0 ? " m\n" : " l\n");
            }
            stream << (closed ? "s\n" : "S\n");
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
    // Multi-point paths emit native R12 POLYLINE/VERTEX/SEQEND so CAD & Illustrator select continuous chains!
    oss << "0\nSECTION\n2\nENTITIES\n";
    auto emitDxfLayer = [&](const char* layerName, const std::vector<VectorPolyline>& paths) {
        for (const auto& pl : paths) {
            if (pl.pts.size() < 2) continue;
            if (pl.pts.size() == 2) {
                const double x1 = pl.pts[0].x - tmp.minX;
                const double y1 = pl.pts[0].y - tmp.minY;
                const double x2 = pl.pts[1].x - tmp.minX;
                const double y2 = pl.pts[1].y - tmp.minY;
                const double dx = x2 - x1;
                const double dy = y2 - y1;
                if (dx * dx + dy * dy < 1e-10) continue;
                oss << "0\nLINE\n8\n" << layerName << "\n"
                    << "10\n" << FmtNum(x1, 4) << "\n20\n" << FmtNum(y1, 4) << "\n30\n0\n"
                    << "11\n" << FmtNum(x2, 4) << "\n21\n" << FmtNum(y2, 4) << "\n31\n0\n";
            } else {
                bool closed = false;
                if (pl.pts.size() >= 4) {
                    const double dx = pl.pts.back().x - pl.pts.front().x;
                    const double dy = pl.pts.back().y - pl.pts.front().y;
                    closed = (dx * dx + dy * dy) <= 1e-10;
                }
                const size_t emitCount = closed ? (pl.pts.size() - 1) : pl.pts.size();
                if (emitCount < 2) continue;
                oss << "0\nPOLYLINE\n8\n" << layerName << "\n"
                    << "66\n1\n10\n0\n20\n0\n30\n0\n70\n" << (closed ? 1 : 0) << "\n";
                for (size_t i = 0; i < emitCount; ++i) {
                    const double vx = pl.pts[i].x - tmp.minX;
                    const double vy = pl.pts[i].y - tmp.minY;
                    oss << "0\nVERTEX\n8\n" << layerName << "\n"
                        << "10\n" << FmtNum(vx, 4) << "\n20\n" << FmtNum(vy, 4) << "\n30\n0\n";
                }
                oss << "0\nSEQEND\n8\n" << layerName << "\n";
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

// Pure-C++ zero-crash software Z-buffer hidden-line vectorizer (Tier 3 fallback & large assemblies)
bool BuildHiddenLineVectorFromMesh(
    const std::vector<MeshTri3d>& triangles,
    const std::vector<EdgeSeg3d>& edges,
    const CameraSnapshot& camSnap,
    VectorScene& outScene,
    int zBufRes,
    const VectorProgressFn& progressFn,
    const std::atomic<bool>* cancelFlag,
    bool* outCanceled)
{
    outScene = VectorScene{};
    if (outCanceled) *outCanceled = false;
    if (edges.empty()) return false;

    auto isCanceled = [&]() -> bool {
        if (cancelFlag && cancelFlag->load(std::memory_order_relaxed)) {
            if (outCanceled) *outCanceled = true;
            return true;
        }
        return false;
    };
    auto report = [&](double p, const wchar_t* stage) {
        if (progressFn) progressFn(std::clamp(p, 0.0, 1.0), stage);
    };

    if (isCanceled()) return false;
    report(0.02, L"計算投影範圍...");

    // Optional half-space section plane clipping (keeps clipNx*x + clipNy*y + clipNz*z + clipD >= 0)
    std::vector<MeshTri3d> clippedTris;
    std::vector<EdgeSeg3d> clippedEdges;
    if (camSnap.hasClipPlane) {
        const double nx = camSnap.clipNx, ny = camSnap.clipNy, nz = camSnap.clipNz, cd = camSnap.clipD;
        auto sd = [&](const Vec3d& p) -> double { return nx * p.x + ny * p.y + nz * p.z + cd; };
        auto lerp3 = [](const Vec3d& a, const Vec3d& b, double da, double db) -> Vec3d {
            const double denom = da - db;
            const double t = (std::fabs(denom) > 1e-12) ? std::clamp(da / denom, 0.0, 1.0) : 0.5;
            return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
        };

        clippedTris.reserve(triangles.size());
        clippedEdges.reserve(edges.size() + triangles.size() / 8);

        for (const auto& tri : triangles) {
            const Vec3d pts[3] = {tri.p0, tri.p1, tri.p2};
            const double d[3] = {sd(pts[0]), sd(pts[1]), sd(pts[2])};
            const bool in[3] = {d[0] >= -1e-7, d[1] >= -1e-7, d[2] >= -1e-7};
            const int nIn = (in[0] ? 1 : 0) + (in[1] ? 1 : 0) + (in[2] ? 1 : 0);
            if (nIn == 0) continue;
            if (nIn == 3) {
                clippedTris.push_back(tri);
                continue;
            }
            if (nIn == 1) {
                int i0 = in[0] ? 0 : (in[1] ? 1 : 2);
                int i1 = (i0 + 1) % 3;
                int i2 = (i0 + 2) % 3;
                Vec3d q1 = lerp3(pts[i0], pts[i1], d[i0], d[i1]);
                Vec3d q2 = lerp3(pts[i0], pts[i2], d[i0], d[i2]);
                clippedTris.push_back({pts[i0], q1, q2});
                clippedEdges.push_back({q1, q2, true}); // Crisp cross-section cut contour!
            } else { // nIn == 2
                int iOut = !in[0] ? 0 : (!in[1] ? 1 : 2);
                int i1 = (iOut + 1) % 3;
                int i2 = (iOut + 2) % 3;
                Vec3d q1 = lerp3(pts[i1], pts[iOut], d[i1], d[iOut]);
                Vec3d q2 = lerp3(pts[i2], pts[iOut], d[i2], d[iOut]);
                clippedTris.push_back({pts[i1], pts[i2], q2});
                clippedTris.push_back({pts[i1], q2, q1});
                clippedEdges.push_back({q1, q2, true}); // Crisp cross-section cut contour!
            }
        }

        for (const auto& e : edges) {
            const double da = sd(e.a);
            const double db = sd(e.b);
            if (da < -1e-7 && db < -1e-7) continue;
            if (da >= -1e-7 && db >= -1e-7) {
                clippedEdges.push_back(e);
            } else if (da >= -1e-7) {
                clippedEdges.push_back({e.a, lerp3(e.a, e.b, da, db), e.isOutlineCandidate});
            } else {
                clippedEdges.push_back({lerp3(e.b, e.a, db, da), e.b, e.isOutlineCandidate});
            }
        }
        if (clippedEdges.empty()) return false;
    }

    const std::vector<MeshTri3d>& workTris = camSnap.hasClipPlane ? clippedTris : triangles;
    const std::vector<EdgeSeg3d>& workEdges = camSnap.hasClipPlane ? clippedEdges : edges;

    auto sub3 = [](const Vec3d& a, const Vec3d& b) -> Vec3d { return {a.x - b.x, a.y - b.y, a.z - b.z}; };
    auto dot3 = [](const Vec3d& a, const Vec3d& b) -> double { return a.x * b.x + a.y * b.y + a.z * b.z; };
    auto cross3 = [](const Vec3d& a, const Vec3d& b) -> Vec3d {
        return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    };
    auto norm3 = [&](const Vec3d& v) -> Vec3d {
        const double m = std::sqrt(dot3(v, v));
        return (m > 1e-12) ? Vec3d{v.x / m, v.y / m, v.z / m} : Vec3d{0.0, 0.0, 1.0};
    };

    const Vec3d cen{camSnap.cenX, camSnap.cenY, camSnap.cenZ};
    const Vec3d eye{camSnap.eyeX, camSnap.eyeY, camSnap.eyeZ};
    Vec3d vEye = sub3(eye, cen);
    const double eyeDist = std::sqrt(dot3(vEye, vEye));
    const Vec3d viewDir = (eyeDist > 1e-6) ? Vec3d{vEye.x / eyeDist, vEye.y / eyeDist, vEye.z / eyeDist}
                                           : Vec3d{0.0, 0.0, 1.0};
    Vec3d upHint{camSnap.upX, camSnap.upY, camSnap.upZ};
    Vec3d rightRaw = cross3(upHint, viewDir);
    if (dot3(rightRaw, rightRaw) < 1e-10) {
        upHint = (std::fabs(viewDir.z) < 0.9) ? Vec3d{0.0, 0.0, 1.0} : Vec3d{0.0, 1.0, 0.0};
        rightRaw = cross3(upHint, viewDir);
    }
    const Vec3d rightDir = norm3(rightRaw);
    const Vec3d upDir = norm3(cross3(viewDir, rightDir));
    const double focus = std::max(1.0, camSnap.focusDist > 1e-3 ? camSnap.focusDist : eyeDist);
    const bool isPersp = camSnap.isPerspective;

    struct ProjPt {
        double u = 0.0;
        double v = 0.0;
        double z = 0.0; // Smaller z = closer to camera
        bool valid = false;
    };

    auto project = [&](const Vec3d& p) -> ProjPt {
        const Vec3d rel = sub3(p, cen);
        const double xc = dot3(rel, rightDir);
        const double yc = dot3(rel, upDir);
        const double zc = dot3(rel, viewDir);
        ProjPt out;
        if (isPersp) {
            const double d = focus - zc;
            if (d <= 1e-3) return out;
            const double s = focus / d;
            out.u = xc * s;
            out.v = yc * s;
            out.z = d;
        } else {
            out.u = xc;
            out.v = yc;
            out.z = -zc;
        }
        out.valid = std::isfinite(out.u) && std::isfinite(out.v) && std::isfinite(out.z);
        return out;
    };

    // 1. Compute 2D projected bounds & depth range
    double minU = std::numeric_limits<double>::max();
    double maxU = std::numeric_limits<double>::lowest();
    double minV = std::numeric_limits<double>::max();
    double maxV = std::numeric_limits<double>::lowest();
    double minZ = std::numeric_limits<double>::max();
    double maxZ = std::numeric_limits<double>::lowest();
    bool anyPt = false;

    auto growBounds = [&](const ProjPt& pp) {
        if (!pp.valid) return;
        if (pp.u < minU) minU = pp.u;
        if (pp.u > maxU) maxU = pp.u;
        if (pp.v < minV) minV = pp.v;
        if (pp.v > maxV) maxV = pp.v;
        if (pp.z < minZ) minZ = pp.z;
        if (pp.z > maxZ) maxZ = pp.z;
        anyPt = true;
    };

    for (const auto& t : workTris) {
        growBounds(project(t.p0));
        growBounds(project(t.p1));
        growBounds(project(t.p2));
    }
    for (const auto& e : workEdges) {
        growBounds(project(e.a));
        growBounds(project(e.b));
    }
    if (!anyPt || isCanceled()) return false;

    const double spanU = std::max(1e-6, maxU - minU);
    const double spanV = std::max(1e-6, maxV - minV);
    const double zSpan = std::max(1e-4, maxZ - minZ);
    const int maxDim = std::clamp(zBufRes, 256, 2560);
    const int margin = 8;
    const double scale = static_cast<double>(maxDim - margin * 2) / std::max(spanU, spanV);
    const int W = std::max(32, static_cast<int>(std::ceil(spanU * scale)) + margin * 2);
    const int H = std::max(32, static_cast<int>(std::ceil(spanV * scale)) + margin * 2);

    auto toPixX = [&](double u) -> double { return (u - minU) * scale + static_cast<double>(margin); };
    auto toPixY = [&](double v) -> double { return (v - minV) * scale + static_cast<double>(margin); };

    // 2. Rasterize all triangles into software float Z-buffer + per-pixel exact depth-slope buffer
    constexpr float kInfZ = std::numeric_limits<float>::infinity();
    const size_t nPix = static_cast<size_t>(W) * static_cast<size_t>(H);
    std::vector<float> zbuf(nPix, kInfZ);
    std::vector<float> zSlopeBuf(nPix, 0.0f);
    const double maxSlopeCap = std::max(zSpan * 0.0025, 1e-4);

    report(0.08, L"建立高精度深度遮蔽圖...");
    const size_t nTris = workTris.size();
    const size_t triProgStride = std::max<size_t>(256, nTris / 40);

    for (size_t ti = 0; ti < nTris; ++ti) {
        if ((ti & 255u) == 0 && isCanceled()) return false;
        if (progressFn && (ti % triProgStride == 0) && nTris > 0) {
            report(0.08 + 0.34 * (static_cast<double>(ti) / static_cast<double>(nTris)), L"建立高精度深度遮蔽圖...");
        }
        const auto& tri = workTris[ti];
        const ProjPt p0 = project(tri.p0);
        const ProjPt p1 = project(tri.p1);
        const ProjPt p2 = project(tri.p2);
        if (!p0.valid || !p1.valid || !p2.valid) continue;

        const double x0 = toPixX(p0.u), y0 = toPixY(p0.v);
        const double x1 = toPixX(p1.u), y1 = toPixY(p1.v);
        const double x2 = toPixX(p2.u), y2 = toPixY(p2.v);

        const double area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
        if (std::fabs(area) < 1e-6) continue;
        const double invArea = 1.0 / area;

        const int bx0 = std::max(0, static_cast<int>(std::floor(std::min({x0, x1, x2}))));
        const int bx1 = std::min(W - 1, static_cast<int>(std::ceil(std::max({x0, x1, x2}))));
        const int by0 = std::max(0, static_cast<int>(std::floor(std::min({y0, y1, y2}))));
        const int by1 = std::min(H - 1, static_cast<int>(std::ceil(std::max({y0, y1, y2}))));
        if (bx0 > bx1 || by0 > by1) continue;

        // Exact screen-space depth gradient |dz/dx| + |dz/dy| of this triangle (tight per-pixel bias!)
        const double dw0dx = (y1 - y2) * invArea;
        const double dw0dy = (x2 - x1) * invArea;
        const double dw1dx = (y2 - y0) * invArea;
        const double dw1dy = (x0 - x2) * invArea;
        const double dw2dx = -(dw0dx + dw1dx);
        const double dw2dy = -(dw0dy + dw1dy);
        const double dzdx = dw0dx * p0.z + dw1dx * p1.z + dw2dx * p2.z;
        const double dzdy = dw0dy * p0.z + dw1dy * p1.z + dw2dy * p2.z;
        const float triSlope = static_cast<float>(std::min(std::fabs(dzdx) + std::fabs(dzdy), maxSlopeCap));

        const double z0 = isPersp ? (1.0 / std::max(1e-6, p0.z)) : p0.z;
        const double z1 = isPersp ? (1.0 / std::max(1e-6, p1.z)) : p1.z;
        const double z2 = isPersp ? (1.0 / std::max(1e-6, p2.z)) : p2.z;

        for (int py = by0; py <= by1; ++py) {
            const double cy = static_cast<double>(py) + 0.5;
            const size_t rowOff = static_cast<size_t>(py) * static_cast<size_t>(W);
            for (int px = bx0; px <= bx1; ++px) {
                const double cx = static_cast<double>(px) + 0.5;
                const double w0 = ((x1 - cx) * (y2 - cy) - (x2 - cx) * (y1 - cy)) * invArea;
                const double w1 = ((x2 - cx) * (y0 - cy) - (x0 - cx) * (y2 - cy)) * invArea;
                const double w2 = 1.0 - w0 - w1;
                if (w0 >= -1.5e-3 && w1 >= -1.5e-3 && w2 >= -1.5e-3) {
                    const double interp = w0 * z0 + w1 * z1 + w2 * z2;
                    const float zVal = isPersp
                                           ? static_cast<float>(1.0 / std::max(1e-9, interp))
                                           : static_cast<float>(interp);
                    const size_t pidx = rowOff + static_cast<size_t>(px);
                    if (zVal < zbuf[pidx]) {
                        zbuf[pidx] = zVal;
                        zSlopeBuf[pidx] = triSlope;
                    }
                }
            }
        }
    }

    if (isCanceled()) return false;
    report(0.42, L"裁切可見線段...");

    // 3. Test every 3D edge against the Z-buffer using exact per-pixel slope bias (zero behind-shell leak!)
    const float baseEps = static_cast<float>(std::max(zSpan * 0.00025, 1e-4));

    auto isSampleVisible = [&](double px, double py, double z) -> bool {
        const int ix = static_cast<int>(std::floor(px));
        const int iy = static_cast<int>(std::floor(py));
        if (ix < 0 || ix >= W || iy < 0 || iy >= H) return true;
        const size_t pidx = static_cast<size_t>(iy) * static_cast<size_t>(W) + static_cast<size_t>(ix);
        const float zb = zbuf[pidx];
        if (!std::isfinite(zb)) return true;
        const float localBias = baseEps + 0.70f * zSlopeBuf[pidx];
        return static_cast<float>(z) <= zb + localBias;
    };

    auto touchesBackground = [&](double px, double py) -> bool {
        const int ix = static_cast<int>(std::floor(px));
        const int iy = static_cast<int>(std::floor(py));
        for (int dy = -2; dy <= 2; ++dy) {
            const int ny = iy + dy;
            if (ny < 0 || ny >= H) return true;
            const size_t rowOff = static_cast<size_t>(ny) * static_cast<size_t>(W);
            for (int dx = -2; dx <= 2; ++dx) {
                const int nx = ix + dx;
                if (nx < 0 || nx >= W) return true;
                if (!std::isfinite(zbuf[rowOff + static_cast<size_t>(nx)])) return true;
            }
        }
        return false;
    };

    outScene.outerPaths.reserve(workEdges.size() / 4);
    outScene.innerPaths.reserve(workEdges.size() / 2);

    const size_t nEdges = workEdges.size();
    const size_t edgeProgStride = std::max<size_t>(256, nEdges / 40);

    for (size_t ei = 0; ei < nEdges; ++ei) {
        if ((ei & 255u) == 0 && isCanceled()) return false;
        if (progressFn && (ei % edgeProgStride == 0) && nEdges > 0) {
            report(0.42 + 0.44 * (static_cast<double>(ei) / static_cast<double>(nEdges)), L"裁切可見線段...");
        }
        const auto& edge = workEdges[ei];
        const ProjPt pa = project(edge.a);
        const ProjPt pb = project(edge.b);
        if (!pa.valid || !pb.valid) continue;

        const double ax = toPixX(pa.u), ay = toPixY(pa.v);
        const double bx = toPixX(pb.u), by = toPixY(pb.v);
        const double pixLen = std::hypot(bx - ax, by - ay);
        if (pixLen < 0.35) continue;

        const int nSteps = std::clamp(static_cast<int>(std::ceil(pixLen / 1.5)), 1, 256);
        bool inRun = false;
        Vec2d runStart{};
        Vec2d runEnd{};
        int runSamples = 0;
        int runBgHits = 0;

        auto flushRun = [&]() {
            if (!inRun) return;
            const double dx = runEnd.x - runStart.x;
            const double dy = runEnd.y - runStart.y;
            if (dx * dx + dy * dy > 1e-8) {
                const bool isOuter = edge.isOutlineCandidate && (runBgHits * 2 >= std::max(1, runSamples));
                auto& dst = isOuter ? outScene.outerPaths : outScene.innerPaths;
                dst.push_back(VectorPolyline{{runStart, runEnd}});
            }
            inRun = false;
            runSamples = 0;
            runBgHits = 0;
        };

        for (int s = 0; s <= nSteps; ++s) {
            const double t = static_cast<double>(s) / static_cast<double>(nSteps);
            const Vec3d p3{
                edge.a.x + (edge.b.x - edge.a.x) * t,
                edge.a.y + (edge.b.y - edge.a.y) * t,
                edge.a.z + (edge.b.z - edge.a.z) * t
            };
            const ProjPt pp = project(p3);
            if (!pp.valid) {
                flushRun();
                continue;
            }
            const double px = toPixX(pp.u);
            const double py = toPixY(pp.v);
            if (isSampleVisible(px, py, pp.z)) {
                const Vec2d cur{pp.u, pp.v};
                if (!inRun) {
                    runStart = cur;
                    runEnd = cur;
                    inRun = true;
                    runSamples = 1;
                    runBgHits = (edge.isOutlineCandidate && touchesBackground(px, py)) ? 1 : 0;
                } else {
                    runEnd = cur;
                    ++runSamples;
                    if (edge.isOutlineCandidate && touchesBackground(px, py)) ++runBgHits;
                }
            } else {
                flushRun();
            }
        }
        flushRun();
    }

    if (isCanceled()) return false;
    report(0.88, L"縫合連續曲線與簡化節點...");
    outScene.Optimize();
    report(1.0, L"向量計算完成");
    return !outScene.Empty();
}

#ifndef IDLV_HEADLESS_TEST

#ifdef _WIN32
// Plain-C SEH wrapper (no C++ objects with destructors on this frame -> MSVC /EHsc safe!)
static bool InvokeWithSehGuard(bool (*fn)(void*), void* ctx) {
    __try {
        return fn(ctx);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
#else
static bool InvokeWithSehGuard(bool (*fn)(void*), void* ctx) {
    return fn(ctx);
}
#endif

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

struct HlrCallCtx {
    const std::vector<TopoDS_Shape>* visibleShapes = nullptr;
    const TopoDS_Compound* sceneComp = nullptr;
    const HLRAlgo_Projector* proj = nullptr;
    const CameraSnapshot* camSnap = nullptr;
    double defl = 0.05;
    VectorScene* outScene = nullptr;
    const VectorProgressFn* progressFn = nullptr;
    const std::atomic<bool>* cancelFlag = nullptr;
    bool* outCanceled = nullptr;
};

static bool IsHlrCanceled(const HlrCallCtx* ctx) {
    if (ctx && ctx->cancelFlag && ctx->cancelFlag->load(std::memory_order_relaxed)) {
        if (ctx->outCanceled) *(ctx->outCanceled) = true;
        return true;
    }
    return false;
}

static void ReportHlrProgress(const HlrCallCtx* ctx, double p, const wchar_t* stage) {
    if (ctx && ctx->progressFn && *(ctx->progressFn)) {
        (*(ctx->progressFn))(std::clamp(p, 0.0, 1.0), stage);
    }
}

static bool RunExactHlrBody(void* raw) {
    auto* ctx = static_cast<HlrCallCtx*>(raw);
    *(ctx->outScene) = VectorScene{};
    try {
        if (IsHlrCanceled(ctx)) return false;
        ReportHlrProgress(ctx, 0.12, L"解析 B-Rep 精確隱藏線...");
        Handle(HLRBRep_Algo) hlr = new HLRBRep_Algo();
        hlr->Add(*(ctx->sceneComp));
        hlr->Projector(*(ctx->proj));
        hlr->Update();
        if (IsHlrCanceled(ctx)) return false;
        ReportHlrProgress(ctx, 0.48, L"計算遮蔽交線...");
        hlr->Hide();
        if (IsHlrCanceled(ctx)) return false;

        ReportHlrProgress(ctx, 0.72, L"擷取可見輪廓與特徵線...");
        HLRBRep_HLRToShape hlrToShape(hlr);
        DiscretizeCompoundToPolylines(hlrToShape.OutLineVCompound(), ctx->defl, ctx->outScene->outerPaths);
        DiscretizeCompoundToPolylines(hlrToShape.VCompound(), ctx->defl, ctx->outScene->innerPaths);
        DiscretizeCompoundToPolylines(hlrToShape.Rg1LineVCompound(), ctx->defl, ctx->outScene->innerPaths);
        if (IsHlrCanceled(ctx)) return false;

        ReportHlrProgress(ctx, 0.88, L"縫合連續曲線與簡化節點...");
        ctx->outScene->Optimize();
        ReportHlrProgress(ctx, 0.96, L"隱藏線計算完成");
        return !ctx->outScene->Empty();
    } catch (...) {
        *(ctx->outScene) = VectorScene{};
        return false;
    }
}

static bool RunPolyHlrDirectBody(void* raw) {
    auto* ctx = static_cast<HlrCallCtx*>(raw);
    *(ctx->outScene) = VectorScene{};
    try {
        if (IsHlrCanceled(ctx)) return false;
        ReportHlrProgress(ctx, 0.12, L"載入多邊形隱藏線引擎...");
        Handle(HLRBRep_PolyAlgo) polyAlgo = new HLRBRep_PolyAlgo();
        polyAlgo->Load(*(ctx->sceneComp));
        polyAlgo->Projector(*(ctx->proj));
        polyAlgo->Update();
        if (IsHlrCanceled(ctx)) return false;

        ReportHlrProgress(ctx, 0.45, L"擷取可見線段...");
        // Direct BiPoint visible-segment extraction (skips creating hundreds of thousands of TopoDS_Edges!)
        const HLRAlgo_Projector& prj = polyAlgo->Projector();
        HLRAlgo_EdgeIterator it;
        HLRAlgo_EdgeStatus status;
        TopoDS_Shape sRef;
        bool reg1 = false, regn = false, outl = false, intl = false;

        size_t iterCount = 0;
        for (polyAlgo->InitHide(); polyAlgo->MoreHide(); polyAlgo->NextHide()) {
            if ((++iterCount & 511u) == 0 && IsHlrCanceled(ctx)) {
                *(ctx->outScene) = VectorScene{};
                return false;
            }
            HLRAlgo_BiPoint::PointsT& pts = polyAlgo->Hide(status, sRef, reg1, regn, outl, intl);
            if (intl) continue; // Skip internal triangulation diagonals

            gp_Pnt2d p1, p2;
            prj.Project(gp_Pnt(pts.Pnt1), p1);
            prj.Project(gp_Pnt(pts.Pnt2), p2);
            const double dx = p2.X() - p1.X();
            const double dy = p2.Y() - p1.Y();
            if (!std::isfinite(dx) || !std::isfinite(dy) || (dx * dx + dy * dy) < 1e-10) continue;

            auto& dst = outl ? ctx->outScene->outerPaths : ctx->outScene->innerPaths;
            double sta = 0.0, end = 0.0;
            float tolSta = 0.0f, tolEnd = 0.0f;
            for (it.InitVisible(status); it.MoreVisible(); it.NextVisible()) {
                it.Visible(sta, tolSta, end, tolEnd);
                const Vec2d a{p1.X() + sta * dx, p1.Y() + sta * dy};
                const Vec2d b{p1.X() + end * dx, p1.Y() + end * dy};
                if (std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(b.x) && std::isfinite(b.y)) {
                    const double sdx = b.x - a.x;
                    const double sdy = b.y - a.y;
                    if (sdx * sdx + sdy * sdy > 1e-10) {
                        dst.push_back(VectorPolyline{{a, b}});
                    }
                }
            }
        }

        if (IsHlrCanceled(ctx)) {
            *(ctx->outScene) = VectorScene{};
            return false;
        }
        ReportHlrProgress(ctx, 0.86, L"縫合連續曲線與簡化節點...");
        ctx->outScene->Optimize();
        ReportHlrProgress(ctx, 0.96, L"隱藏線計算完成");
        return !ctx->outScene->Empty();
    } catch (...) {
        *(ctx->outScene) = VectorScene{};
        return false;
    }
}

static bool RunSoftwareZBufferHlrBody(void* raw) {
    auto* ctx = static_cast<HlrCallCtx*>(raw);
    *(ctx->outScene) = VectorScene{};
    try {
        if (IsHlrCanceled(ctx)) return false;
        ReportHlrProgress(ctx, 0.05, L"蒐集可見零件網格與特徵邊...");

        const CameraSnapshot& cam = *(ctx->camSnap);
        const gp_Pnt eyePnt(cam.eyeX, cam.eyeY, cam.eyeZ);
        const gp_Pnt cenPnt(cam.cenX, cam.cenY, cam.cenZ);
        gp_Vec orthoViewVec(cenPnt, eyePnt);
        if (orthoViewVec.Magnitude() < 1e-6) orthoViewVec = gp_Vec(0.0, 0.0, 1.0);
        orthoViewVec.Normalize();

        std::vector<MeshTri3d> triangles;
        std::vector<EdgeSeg3d> edges;
        triangles.reserve(65536);
        edges.reserve(32768);

        struct VKey {
            int64_t x, y, z;
            bool operator==(const VKey& o) const { return x == o.x && y == o.y && z == o.z; }
        };
        struct VKeyHash {
            size_t operator()(const VKey& k) const {
                size_t h = static_cast<size_t>(k.x) * 73856093u;
                h ^= static_cast<size_t>(k.y) * 19349663u;
                h ^= static_cast<size_t>(k.z) * 83492791u;
                return h;
            }
        };
        struct SilEdgeRec {
            int count = 0;
            bool hasFront = false;
            bool hasBack = false;
        };

        auto makeEdgeKey = [](int a, int b) -> uint64_t {
            const uint32_t lo = static_cast<uint32_t>(std::min(a, b));
            const uint32_t hi = static_cast<uint32_t>(std::max(a, b));
            return (static_cast<uint64_t>(lo) << 32) | static_cast<uint64_t>(hi);
        };

        const size_t totalShapes = ctx->visibleShapes->size();
        const size_t shapeProgStride = std::max<size_t>(1, totalShapes / 30);

        for (size_t si = 0; si < totalShapes; ++si) {
            if (IsHlrCanceled(ctx)) return false;
            if ((si % shapeProgStride) == 0 && totalShapes > 0) {
                ReportHlrProgress(
                    ctx,
                    0.05 + 0.27 * (static_cast<double>(si) / static_cast<double>(totalShapes)),
                    L"蒐集可見零件網格與特徵邊...");
            }
            const auto& shape = (*(ctx->visibleShapes))[si];
            if (shape.IsNull()) continue;

            // Per-part quantized vertex weld for clean curved-surface silhouette edge detection
            std::unordered_map<VKey, int, VKeyHash> vmap;
            std::vector<Vec3d> weldedPts;
            std::unordered_map<uint64_t, SilEdgeRec> silEdges;

            // 1. Gather all triangulated faces & detect front/back silhouette edges
            for (TopExp_Explorer fExp(shape, TopAbs_FACE); fExp.More(); fExp.Next()) {
                try {
                    const TopoDS_Face& face = TopoDS::Face(fExp.Current());
                    TopLoc_Location loc;
                    Handle(Poly_Triangulation) tri = BRep_Tool::Triangulation(face, loc);
                    if (tri.IsNull() || tri->NbNodes() < 3 || tri->NbTriangles() < 1) continue;

                    const gp_Trsf trsf = loc.Transformation();
                    const bool hasTrsf = !loc.IsIdentity();
                    const int nNodes = tri->NbNodes();
                    const int nTris = tri->NbTriangles();

                    std::vector<int> localToWeld(static_cast<size_t>(nNodes) + 1, 0);
                    for (int i = 1; i <= nNodes; ++i) {
                        gp_Pnt p = tri->Node(i);
                        if (hasTrsf) p.Transform(trsf);
                        const VKey k{
                            static_cast<int64_t>(std::llround(p.X() * 100.0)),
                            static_cast<int64_t>(std::llround(p.Y() * 100.0)),
                            static_cast<int64_t>(std::llround(p.Z() * 100.0))
                        };
                        auto [it, ins] = vmap.emplace(k, static_cast<int>(weldedPts.size()));
                        if (ins) {
                            weldedPts.push_back({p.X(), p.Y(), p.Z()});
                        }
                        localToWeld[static_cast<size_t>(i)] = it->second;
                    }

                    const bool reversed = (face.Orientation() == TopAbs_REVERSED);
                    for (int t = 1; t <= nTris; ++t) {
                        int i1 = 0, i2 = 0, i3 = 0;
                        tri->Triangle(t).Get(i1, i2, i3);
                        if (i1 < 1 || i1 > nNodes || i2 < 1 || i2 > nNodes || i3 < 1 || i3 > nNodes) continue;
                        if (reversed) std::swap(i2, i3);
                        const int w1 = localToWeld[static_cast<size_t>(i1)];
                        const int w2 = localToWeld[static_cast<size_t>(i2)];
                        const int w3 = localToWeld[static_cast<size_t>(i3)];
                        if (w1 == w2 || w2 == w3 || w3 == w1) continue;

                        const Vec3d& a = weldedPts[static_cast<size_t>(w1)];
                        const Vec3d& b = weldedPts[static_cast<size_t>(w2)];
                        const Vec3d& c = weldedPts[static_cast<size_t>(w3)];
                        triangles.push_back({a, b, c});

                        // Determine camera-facing sign for smooth curved silhouette detection
                        const double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
                        const double vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
                        const double nx = uy * vz - uz * vy;
                        const double ny = uz * vx - ux * vz;
                        const double nz = ux * vy - uy * vx;

                        double dotCam = 0.0;
                        if (cam.isPerspective) {
                            const double cx = (a.x + b.x + c.x) / 3.0;
                            const double cy = (a.y + b.y + c.y) / 3.0;
                            const double cz = (a.z + b.z + c.z) / 3.0;
                            dotCam = nx * (cam.eyeX - cx) + ny * (cam.eyeY - cy) + nz * (cam.eyeZ - cz);
                        } else {
                            dotCam = nx * orthoViewVec.X() + ny * orthoViewVec.Y() + nz * orthoViewVec.Z();
                        }
                        const bool isFront = (dotCam > 0.0);

                        const int pairs[3][2] = {{w1, w2}, {w2, w3}, {w3, w1}};
                        for (const auto& pr : pairs) {
                            auto& rec = silEdges[makeEdgeKey(pr[0], pr[1])];
                            ++rec.count;
                            if (isFront) rec.hasFront = true;
                            else rec.hasBack = true;
                        }
                    }
                } catch (...) {
                    // Skip malformed face safely
                }
            }

            // 2. Gather crisp B-Rep edges (OCCT 8.0 native NCollection container, zero deprecation warnings!)
            NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> edgeFaces;
            TopExp::MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, edgeFaces);
            const bool hasBRepEdges = (edgeFaces.Extent() > 0);

            // Emit smooth-surface horizon silhouette edges (and open mesh boundaries ONLY on pure-mesh STL/3MF shapes)
            for (const auto& kv : silEdges) {
                const SilEdgeRec& rec = kv.second;
                if ((rec.hasFront && rec.hasBack) || (!hasBRepEdges && rec.count == 1)) {
                    const int a = static_cast<int>(kv.first >> 32);
                    const int b = static_cast<int>(kv.first & 0xFFFFFFFFu);
                    edges.push_back({weldedPts[static_cast<size_t>(a)], weldedPts[static_cast<size_t>(b)], true});
                }
            }

            for (int ei = 1; ei <= edgeFaces.Extent(); ++ei) {
                try {
                    const TopoDS_Edge& e = TopoDS::Edge(edgeFaces.FindKey(ei));
                    if (e.IsNull() || BRep_Tool::Degenerated(e)) continue;

                    bool extracted = false;
                    // Fast path A: PolygonOnTriangulation from an adjacent triangulated face
                    const auto& adjFaces = edgeFaces.FindFromIndex(ei);
                    if (!adjFaces.IsEmpty()) {
                        const TopoDS_Face& f = TopoDS::Face(adjFaces.First());
                        TopLoc_Location fLoc;
                        Handle(Poly_Triangulation) fTri = BRep_Tool::Triangulation(f, fLoc);
                        if (!fTri.IsNull()) {
                            Handle(Poly_PolygonOnTriangulation) poly = BRep_Tool::PolygonOnTriangulation(e, fTri, fLoc);
                            if (!poly.IsNull() && poly->NbNodes() >= 2) {
                                const auto& nodes = poly->Nodes();
                                const gp_Trsf trsf = fLoc.Transformation();
                                const bool hasTrsf = !fLoc.IsIdentity();
                                const int nTriN = fTri->NbNodes();
                                for (int k = nodes.Lower(); k < nodes.Upper(); ++k) {
                                    const int i0 = nodes(k);
                                    const int i1 = nodes(k + 1);
                                    if (i0 < 1 || i0 > nTriN || i1 < 1 || i1 > nTriN) continue;
                                    gp_Pnt p0 = fTri->Node(i0);
                                    gp_Pnt p1 = fTri->Node(i1);
                                    if (hasTrsf) { p0.Transform(trsf); p1.Transform(trsf); }
                                    edges.push_back({{p0.X(), p0.Y(), p0.Z()}, {p1.X(), p1.Y(), p1.Z()}, true});
                                }
                                extracted = true;
                            }
                        }
                    }

                    // Fast path B: 3D Polygon stored on edge
                    if (!extracted) {
                        TopLoc_Location eLoc;
                        Handle(Poly_Polygon3D) poly3d = BRep_Tool::Polygon3D(e, eLoc);
                        if (!poly3d.IsNull() && poly3d->NbNodes() >= 2) {
                            const auto& nodes = poly3d->Nodes();
                            const gp_Trsf trsf = eLoc.Transformation();
                            const bool hasTrsf = !eLoc.IsIdentity();
                            for (int k = nodes.Lower(); k < nodes.Upper(); ++k) {
                                gp_Pnt p0 = nodes(k);
                                gp_Pnt p1 = nodes(k + 1);
                                if (hasTrsf) { p0.Transform(trsf); p1.Transform(trsf); }
                                edges.push_back({{p0.X(), p0.Y(), p0.Z()}, {p1.X(), p1.Y(), p1.Z()}, true});
                            }
                            extracted = true;
                        }
                    }

                    // Fallback C: Analytical curve discretization
                    if (!extracted) {
                        BRepAdaptor_Curve c(e);
                        const double u0 = c.FirstParameter();
                        const double u1 = c.LastParameter();
                        if (!std::isfinite(u0) || !std::isfinite(u1) || std::fabs(u1 - u0) < 1e-9) continue;
                        if (c.GetType() == GeomAbs_Line) {
                            gp_Pnt p0 = c.Value(u0);
                            gp_Pnt p1 = c.Value(u1);
                            edges.push_back({{p0.X(), p0.Y(), p0.Z()}, {p1.X(), p1.Y(), p1.Z()}, true});
                        } else {
                            constexpr int kSegs = 12;
                            gp_Pnt prev = c.Value(u0);
                            for (int s = 1; s <= kSegs; ++s) {
                                const double u = u0 + (u1 - u0) * (static_cast<double>(s) / kSegs);
                                gp_Pnt cur = c.Value(u);
                                edges.push_back({{prev.X(), prev.Y(), prev.Z()}, {cur.X(), cur.Y(), cur.Z()}, true});
                                prev = cur;
                            }
                        }
                    }
                } catch (...) {
                    // Skip malformed edge safely
                }
            }
        }

        if (edges.empty() || IsHlrCanceled(ctx)) return false;

        VectorProgressFn mappedProg;
        if (ctx->progressFn && *(ctx->progressFn)) {
            mappedProg = [ctx](double p, const wchar_t* stg) {
                ReportHlrProgress(ctx, 0.32 + p * 0.64, stg);
            };
        }
        return BuildHiddenLineVectorFromMesh(
            triangles, edges, cam, *(ctx->outScene), 2560, mappedProg, ctx->cancelFlag, ctx->outCanceled);
    } catch (...) {
        *(ctx->outScene) = VectorScene{};
        return false;
    }
}

bool ExtractVectorSceneHLR(
    const std::vector<TopoDS_Shape>& visibleShapes,
    const CameraSnapshot& camSnap,
    bool preferPolyAlgo,
    VectorScene& outScene,
    std::wstring& outError,
    const VectorProgressFn& progressFn,
    const std::atomic<bool>* cancelFlag,
    bool* outCanceled)
{
    outScene = VectorScene{};
    outError.clear();
    if (outCanceled) *outCanceled = false;

    if (visibleShapes.empty()) {
        outError = L"畫面上目前沒有顯示任何零件。";
        return false;
    }
    if (cancelFlag && cancelFlag->load(std::memory_order_relaxed)) {
        if (outCanceled) *outCanceled = true;
        return false;
    }
    if (progressFn) progressFn(0.02, L"初始化投影視角...");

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

    // Combine visible shapes and count total faces to select the fastest, safest HLR tier
    BRep_Builder builder;
    TopoDS_Compound sceneComp;
    builder.MakeCompound(sceneComp);
    int added = 0;
    size_t totalFaces = 0;
    for (const auto& s : visibleShapes) {
        if (!s.IsNull()) {
            builder.Add(sceneComp, s);
            ++added;
            if (totalFaces <= 3000) {
                for (TopExp_Explorer fe(s, TopAbs_FACE); fe.More(); fe.Next()) {
                    ++totalFaces;
                    if (totalFaces > 3000) break;
                }
            }
        }
    }
    if (added == 0) {
        outError = L"畫面上目前沒有可匯出的 3D 幾何。";
        return false;
    }

    bool canceledLocal = false;
    HlrCallCtx ctx;
    ctx.visibleShapes = &visibleShapes;
    ctx.sceneComp = &sceneComp;
    ctx.proj = &proj;
    ctx.camSnap = &camSnap;
    ctx.defl = std::clamp(camSnap.focusDist * 0.00045, 0.015, 0.25);
    ctx.outScene = &outScene;
    ctx.progressFn = progressFn ? &progressFn : nullptr;
    ctx.cancelFlag = cancelFlag;
    ctx.outCanceled = &canceledLocal;

    bool ok = false;

    // Tier 1: Exact Analytical OCCT HLR (only for small clean unclipped B-Rep models <= 15 parts & <= 250 faces)
    if (!camSnap.hasClipPlane && !preferPolyAlgo && added <= 15 && totalFaces <= 250 && !canceledLocal) {
        ok = InvokeWithSehGuard(RunExactHlrBody, &ctx);
    }

    // Tier 2: Fast Direct-BiPoint OCCT Polyhedral HLR (medium unclipped assemblies <= 150 parts & <= 2500 faces)
    if (!ok && !camSnap.hasClipPlane && !canceledLocal && added <= 150 && totalFaces <= 2500) {
        ok = InvokeWithSehGuard(RunPolyHlrDirectBody, &ctx);
    }

    // Tier 3: Pure-C++ Software Z-Buffer Hidden-Line Vectorizer (section cuts, 1000+ part assemblies & universal fallback!)
    if (!ok && !canceledLocal) {
        ok = InvokeWithSehGuard(RunSoftwareZBufferHlrBody, &ctx);
    }

    if (canceledLocal || (cancelFlag && cancelFlag->load(std::memory_order_relaxed))) {
        if (outCanceled) *outCanceled = true;
        outScene = VectorScene{};
        return false;
    }

    if (!ok || outScene.Empty()) {
        outError = L"隱藏線向量運算未產生有效線段（模型可能為空或無有效邊緣）。";
        return false;
    }
    return true;
}

#endif // !IDLV_HEADLESS_TEST

} // namespace idlv
