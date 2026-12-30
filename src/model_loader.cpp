#include "app_internal.h"

class CountingFileBuf : public std::streambuf {
public:
    CountingFileBuf(std::ifstream& file, uint64_t totalBytes,
                    std::atomic<double>& progress, double startP, double endP)
        : m_file(file),
          m_total(std::max<uint64_t>(1, totalBytes)),
          m_progress(progress),
          m_start(startP),
          m_span(endP - startP),
          m_buf(1024 * 1024) {}

protected:
    int_type underflow() override {
        if (gptr() < egptr()) return traits_type::to_int_type(*gptr());
        m_file.read(m_buf.data(), static_cast<std::streamsize>(m_buf.size()));
        std::streamsize n = m_file.gcount();
        if (n <= 0) return traits_type::eof();
        m_read += static_cast<uint64_t>(n);
        double frac = std::min(1.0, static_cast<double>(m_read) / static_cast<double>(m_total));
        m_progress.store(m_start + m_span * frac, std::memory_order_relaxed);
        setg(m_buf.data(), m_buf.data(), m_buf.data() + n);
        return traits_type::to_int_type(*gptr());
    }

    pos_type seekoff(off_type off, std::ios_base::seekdir dir, std::ios_base::openmode) override {
        m_file.clear();
        if (dir == std::ios_base::cur) {
            std::streamoff unread = egptr() - gptr();
            m_file.seekg(off - unread, std::ios_base::cur);
        } else {
            m_file.seekg(off, dir);
        }
        setg(nullptr, nullptr, nullptr);
        pos_type pos = m_file.tellg();
        if (pos >= 0) m_read = static_cast<uint64_t>(pos);
        return pos;
    }

    pos_type seekpos(pos_type pos, std::ios_base::openmode mode) override {
        return seekoff(off_type(pos), std::ios_base::beg, mode);
    }

private:
    std::ifstream& m_file;
    uint64_t m_total = 1;
    uint64_t m_read = 0;
    std::atomic<double>& m_progress;
    double m_start = 0.0;
    double m_span = 0.4;
    std::vector<char> m_buf;
};

class AppProgressIndicator : public Message_ProgressIndicator {
public:
    AppProgressIndicator(std::atomic<double>& progress, double startP, double endP)
        : m_progress(progress), m_start(startP), m_span(endP - startP) {}

    void Show(const Message_ProgressScope&, const bool) override {
        double p = std::clamp(GetPosition(), 0.0, 1.0);
        m_progress.store(m_start + m_span * p, std::memory_order_relaxed);
    }

private:
    std::atomic<double>& m_progress;
    double m_start;
    double m_span;
};

static void PruneAndNormalizeModelTree(
    std::vector<TreeNode>& tree,
    std::vector<PartEntry>& parts)
{
    if (tree.empty()) {
        // Fallback: build a flat root list matching parts
        tree.reserve(parts.size());
        for (int i = 0; i < static_cast<int>(parts.size()); ++i) {
            TreeNode leaf;
            leaf.name = parts[static_cast<size_t>(i)].name;
            leaf.isAssembly = false;
            leaf.parentIdx = -1;
            leaf.depth = 0;
            leaf.partIdx = i;
            leaf.expanded = false;
            tree.push_back(std::move(leaf));
            parts[static_cast<size_t>(i)].treeNodeIdx = i;
        }
        return;
    }

    const int n = static_cast<int>(tree.size());
    std::vector<uint8_t> hasLeaf(static_cast<size_t>(n), 0);
    // Parent always has smaller index than child during DFS pre-order construction
    for (int i = n - 1; i >= 0; --i) {
        const TreeNode& nd = tree[static_cast<size_t>(i)];
        if (!nd.isAssembly) {
            if (nd.partIdx >= 0 && nd.partIdx < static_cast<int>(parts.size())) {
                hasLeaf[static_cast<size_t>(i)] = 1;
            }
        } else {
            for (int c : nd.children) {
                if (c >= 0 && c < n && hasLeaf[static_cast<size_t>(c)]) {
                    hasLeaf[static_cast<size_t>(i)] = 1;
                    break;
                }
            }
        }
    }

    std::vector<int> oldToNew(static_cast<size_t>(n), -1);
    std::vector<TreeNode> clean;
    clean.reserve(tree.size());
    for (int i = 0; i < n; ++i) {
        if (!hasLeaf[static_cast<size_t>(i)]) continue;
        oldToNew[static_cast<size_t>(i)] = static_cast<int>(clean.size());
        clean.push_back(tree[static_cast<size_t>(i)]);
    }

    if (clean.empty()) {
        tree.clear();
        PruneAndNormalizeModelTree(tree, parts);
        return;
    }

    // Remap parentIdx, children, depths, and PartEntry::treeNodeIdx
    for (size_t i = 0; i < clean.size(); ++i) {
        TreeNode& nd = clean[i];
        nd.parentIdx = (nd.parentIdx >= 0 && nd.parentIdx < n) ? oldToNew[static_cast<size_t>(nd.parentIdx)] : -1;
        std::vector<int> newCh;
        newCh.reserve(nd.children.size());
        for (int c : nd.children) {
            if (c >= 0 && c < n && oldToNew[static_cast<size_t>(c)] >= 0) {
                newCh.push_back(oldToNew[static_cast<size_t>(c)]);
            }
        }
        nd.children = std::move(newCh);
        nd.depth = (nd.parentIdx >= 0) ? (clean[static_cast<size_t>(nd.parentIdx)].depth + 1) : 0;
        if (!nd.isAssembly && nd.partIdx >= 0 && nd.partIdx < static_cast<int>(parts.size())) {
            parts[static_cast<size_t>(nd.partIdx)].treeNodeIdx = static_cast<int>(i);
        }
    }

    // Creo-friendly initial expansion: expand top 2 levels for small/medium models, top level only for large assemblies
    const int autoExpandMaxDepth = (clean.size() <= 45) ? 1 : 0;
    for (auto& nd : clean) {
        if (nd.isAssembly) {
            nd.expanded = (nd.depth <= autoExpandMaxDepth);
        } else {
            nd.expanded = false;
        }
    }

    tree = std::move(clean);
}

void DisplayShape(
    const TopoDS_Shape& shape,
    const std::vector<ShapeColorPair>& colors,
    const std::vector<PartEntry>& parts,
    const std::vector<TreeNode>& treeNodes,
    const gp_Pnt& center,
    const std::wstring& infoText)
{
    if (g_app.context.IsNull() || g_app.view.IsNull() || shape.IsNull()) return;

    std::wstring err;
    bool ok = SafeInvoke([&]() {
        if (g_app.measureMode) {
            ExitMeasureMode(false);
        }
        if (g_app.sectionMode) {
            ExitSectionMode(false);
        }
        HideQuickBar();
        g_app.fullShape = shape;
        g_app.stepColors = colors;
        g_app.parts = parts;
        g_app.treeNodes = treeNodes;
        if (g_app.parts.empty()) {
            g_app.parts.push_back({L"模型主體", shape, true, 0});
            g_app.treeNodes.clear();
        }
        g_app.partsSearchQuery.clear();
        if (g_app.hwndPartsSearch) {
            SetWindowTextW(g_app.hwndPartsSearch, L"");
        }
        PruneAndNormalizeModelTree(g_app.treeNodes, g_app.parts);
        RebuildVisibleTreeRows();
        ClearSelectedParts();
        g_app.partsScrollY = 0.0f;
        g_app.partsHoverRow = -1;
        g_app.partsHoverChevron = false;
        g_app.modelCenter = center;
        g_app.rotPivot = center;
        g_app.modelInfoText = infoText;
        g_app.sectionRatio = 0.50f;
        g_app.sectionFlip = false;
        RecomputeSectionBounds();

        BindColorsToParts();
        InitPerPartAisObjects(true, true);
        ResetHistory(L"載入模型");
        RepaintTopBarNow();
        RepaintPartsPanelNow();
    }, &err);

    if (!ok) {
        SetStatusBadge(false, L"顯示模型時發生錯誤", true);
        MessageBoxW(g_app.hwndMain, (L"顯示 3D 模型時發生例外，程式已安全復原：\n" + err).c_str(),
                    L"顯示提醒", MB_OK | MB_ICONWARNING);
    }
}

TopoDS_Shape BuildDefaultDemoShape(
    gp_Pnt& outCenter,
    std::vector<ShapeColorPair>& outColors,
    std::vector<PartEntry>& outParts,
    std::vector<TreeNode>& outTree)
{
    // Minimalist geometric 3D Cat Head echoing the app icon
    // Oriented in Creo Y-up coordinate system (+Y Up, +Z Front, +X Right)
    outCenter = gp_Pnt(0.0, 6.0, 0.0);
    outColors.clear();
    outParts.clear();
    outTree.clear();

    try {
        auto makeTriPrism = [](const gp_Pnt& p0, const gp_Pnt& p1, const gp_Pnt& p2,
                               double zStart, double zThickness) -> TopoDS_Shape {
            BRepBuilderAPI_MakePolygon poly(
                gp_Pnt(p0.X(), p0.Y(), zStart),
                gp_Pnt(p1.X(), p1.Y(), zStart),
                gp_Pnt(p2.X(), p2.Y(), zStart),
                Standard_True);
            BRepBuilderAPI_MakeFace mkFace(poly.Wire(), Standard_True);
            return BRepPrimAPI_MakePrism(mkFace.Face(), gp_Vec(0.0, 0.0, zThickness)).Shape();
        };

        const Quantity_Color colCream(0.96, 0.93, 0.89, Quantity_TOC_RGB);  // Warm ivory cat face
        const Quantity_Color colOrange(0.95, 0.38, 0.12, Quantity_TOC_RGB); // Signature icon orange
        const Quantity_Color colInk(0.13, 0.11, 0.10, Quantity_TOC_RGB);    // Crisp charcoal ink

        // 1. Plump rounded cat head block
        TopoDS_Shape head = BRepPrimAPI_MakeBox(gp_Pnt(-42.0, -28.0, -20.0), gp_Pnt(42.0, 30.0, 20.0)).Shape();
        BRepFilletAPI_MakeFillet headFillet(head);
        for (TopExp_Explorer exp(head, TopAbs_EDGE); exp.More(); exp.Next()) {
            const TopoDS_Edge& e = TopoDS::Edge(exp.Current());
            Bnd_Box eb;
            BRepBndLib::Add(e, eb);
            double x1, y1, z1, x2, y2, z2;
            eb.Get(x1, y1, z1, x2, y2, z2);
            // Round the 4 front-to-back corner edges along Z for a cute chubby cat silhouette
            if ((x2 - x1) < 1e-3 && (y2 - y1) < 1e-3 && (z2 - z1) > 1.0) {
                headFillet.Add(16.0, e);
            }
        }
        headFillet.Build();
        if (headFillet.IsDone()) head = headFillet.Shape();

        // 2. Left & Right pointed ears + signature orange inner-ear triangles
        TopoDS_Shape earL = makeTriPrism(gp_Pnt(-35.0, 22.0, 0.0), gp_Pnt(-27.0, 54.0, 0.0), gp_Pnt(-7.0, 26.0, 0.0), -11.0, 22.0);
        TopoDS_Shape earR = makeTriPrism(gp_Pnt(35.0, 22.0, 0.0), gp_Pnt(27.0, 54.0, 0.0), gp_Pnt(7.0, 26.0, 0.0), -11.0, 22.0);
        TopoDS_Shape innerEarL = makeTriPrism(gp_Pnt(-29.5, 27.0, 0.0), gp_Pnt(-25.0, 45.0, 0.0), gp_Pnt(-13.5, 29.0, 0.0), 11.0, 2.5);
        TopoDS_Shape innerEarR = makeTriPrism(gp_Pnt(29.5, 27.0, 0.0), gp_Pnt(25.0, 45.0, 0.0), gp_Pnt(13.5, 29.0, 0.0), 11.0, 2.5);

        BRep_Builder b;
        TopoDS_Compound earsComp;
        b.MakeCompound(earsComp);
        b.Add(earsComp, earL);
        b.Add(earsComp, earR);
        b.Add(earsComp, innerEarL);
        b.Add(earsComp, innerEarR);

        // 3. Minimalist icon-matching face details (button eyes + tiny orange nose + cheek whiskers)
        TopoDS_Shape eyeL = BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(-16.5, 4.0, 19.5), gp_Dir(0.0, 0.0, 1.0)), 5.0, 3.0).Shape();
        TopoDS_Shape eyeR = BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(16.5, 4.0, 19.5), gp_Dir(0.0, 0.0, 1.0)), 5.0, 3.0).Shape();
        TopoDS_Shape nose = makeTriPrism(gp_Pnt(-5.0, -3.0, 0.0), gp_Pnt(5.0, -3.0, 0.0), gp_Pnt(0.0, -9.5, 0.0), 19.5, 3.0);
        TopoDS_Shape whiskL1 = BRepPrimAPI_MakeBox(gp_Pnt(-48.0, -3.0, 13.0), gp_Pnt(-34.0, -0.4, 16.5)).Shape();
        TopoDS_Shape whiskL2 = BRepPrimAPI_MakeBox(gp_Pnt(-47.0, -10.5, 13.0), gp_Pnt(-34.0, -7.9, 16.5)).Shape();
        TopoDS_Shape whiskR1 = BRepPrimAPI_MakeBox(gp_Pnt(34.0, -3.0, 13.0), gp_Pnt(48.0, -0.4, 16.5)).Shape();
        TopoDS_Shape whiskR2 = BRepPrimAPI_MakeBox(gp_Pnt(34.0, -10.5, 13.0), gp_Pnt(47.0, -7.9, 16.5)).Shape();

        TopoDS_Compound faceComp;
        b.MakeCompound(faceComp);
        b.Add(faceComp, eyeL);
        b.Add(faceComp, eyeR);
        b.Add(faceComp, nose);
        b.Add(faceComp, whiskL1);
        b.Add(faceComp, whiskL2);
        b.Add(faceComp, whiskR1);
        b.Add(faceComp, whiskR2);

        TopoDS_Compound comp;
        b.MakeCompound(comp);
        b.Add(comp, head);
        b.Add(comp, earsComp);
        b.Add(comp, faceComp);

        outColors.emplace_back(head, colCream);
        outColors.emplace_back(earL, colCream);
        outColors.emplace_back(earR, colCream);
        outColors.emplace_back(innerEarL, colOrange);
        outColors.emplace_back(innerEarR, colOrange);
        outColors.emplace_back(eyeL, colInk);
        outColors.emplace_back(eyeR, colInk);
        outColors.emplace_back(nose, colOrange);
        outColors.emplace_back(whiskL1, colInk);
        outColors.emplace_back(whiskL2, colInk);
        outColors.emplace_back(whiskR1, colInk);
        outColors.emplace_back(whiskR2, colInk);

        BRepMesh_IncrementalMesh mesher(comp, 0.08, Standard_False, 0.18, Standard_True);
        mesher.Perform();

        outParts.push_back({L"貓咪頭部 (Cat_Head)", head, true, 1});
        outParts.push_back({L"貓咪雙耳 (Cat_Ears)", earsComp, true, 2});
        outParts.push_back({L"貓咪五官 (Cat_Face)", faceComp, true, 3});

        TreeNode rootAsm;
        rootAsm.name = L"ID_CAT_ASM";
        rootAsm.isAssembly = true;
        rootAsm.parentIdx = -1;
        rootAsm.depth = 0;
        rootAsm.partIdx = -1;
        rootAsm.expanded = true;
        rootAsm.children = {1, 2, 3};
        outTree.push_back(std::move(rootAsm));

        TreeNode nHead;
        nHead.name = L"貓咪頭部 (Cat_Head)";
        nHead.isAssembly = false;
        nHead.parentIdx = 0;
        nHead.depth = 1;
        nHead.partIdx = 0;
        outTree.push_back(std::move(nHead));

        TreeNode nEars;
        nEars.name = L"貓咪雙耳 (Cat_Ears)";
        nEars.isAssembly = false;
        nEars.parentIdx = 0;
        nEars.depth = 1;
        nEars.partIdx = 1;
        outTree.push_back(std::move(nEars));

        TreeNode nFace;
        nFace.name = L"貓咪五官 (Cat_Face)";
        nFace.isAssembly = false;
        nFace.parentIdx = 0;
        nFace.depth = 1;
        nFace.partIdx = 2;
        outTree.push_back(std::move(nFace));

        return comp;
    } catch (...) {
        outCenter = gp_Pnt(50.0, 30.0, 20.0);
        TopoDS_Shape box = BRepPrimAPI_MakeBox(100.0, 60.0, 40.0).Shape();
        outParts.push_back({L"範例方塊 (Box)", box, true, 0});
        TreeNode leaf;
        leaf.name = L"範例方塊 (Box)";
        leaf.isAssembly = false;
        leaf.parentIdx = -1;
        leaf.depth = 0;
        leaf.partIdx = 0;
        outTree.push_back(std::move(leaf));
        return box;
    }
}

// -----------------------------------------------------------------------------
// Iterative XCAF STEP Color + Creo Assembly Tree Extractor + Crash-Proof Loader
// -----------------------------------------------------------------------------

static bool QueryXCAFLabelColor(const Handle(XCAFDoc_ColorTool)& cTool, const TDF_Label& lbl, Quantity_Color& outCol) {
    if (cTool.IsNull() || lbl.IsNull()) return false;
    if (cTool->GetColor(lbl, XCAFDoc_ColorSurf, outCol)) return true;
    if (cTool->GetColor(lbl, XCAFDoc_ColorGen, outCol)) return true;
    if (cTool->GetColor(lbl, XCAFDoc_ColorCurv, outCol)) return true;
    return false;
}

static std::wstring ReadXCAFLabelName(const TDF_Label& lbl) {
    if (lbl.IsNull()) return {};
    Handle(TDataStd_Name) nameAttr;
    if (!lbl.FindAttribute(TDataStd_Name::GetID(), nameAttr) || nameAttr.IsNull()) return {};
    const TCollection_ExtendedString& ext = nameAttr->Get();
    if (ext.IsEmpty()) return {};
    std::wstring ws;
    ws.reserve(static_cast<size_t>(ext.Length()));
    for (int i = 1; i <= ext.Length(); ++i) {
        ws.push_back(static_cast<wchar_t>(ext.Value(i)));
    }
    while (!ws.empty() && (ws.back() == L' ' || ws.back() == L'\t' || ws.back() == L'\r' || ws.back() == L'\n')) ws.pop_back();
    size_t first = 0;
    while (first < ws.size() && (ws[first] == L' ' || ws[first] == L'\t')) ++first;
    ws = ws.substr(first);
    if (ws.empty() || ws == L"NONE" || ws == L"none" ||
        ws == L"Open CASCADE STEP translator" ||
        (ws.size() >= 3 && ws[0] == L'=' && ws[1] == L'>' && ws[2] == L'[')) {
        return {};
    }
    return ws;
}

static bool ExtractXCAFShapesAndColors(
    const Handle(TDocStd_Document)& doc,
    TopoDS_Shape& outShape,
    std::vector<ShapeColorPair>& outColors,
    std::vector<PartEntry>& outParts,
    std::vector<TreeNode>& outTree,
    const std::wstring& fallbackRootName)
{
    outParts.clear();
    outTree.clear();
    if (doc.IsNull()) return false;
    Handle(XCAFDoc_ShapeTool) sTool = XCAFDoc_DocumentTool::ShapeTool(doc->Main());
    Handle(XCAFDoc_ColorTool) cTool = XCAFDoc_DocumentTool::ColorTool(doc->Main());
    if (sTool.IsNull()) return false;

    NCollection_Sequence<TDF_Label> freeShapes;
    sTool->GetFreeShapes(freeShapes);
    if (freeShapes.IsEmpty()) return false;

    struct Node {
        TDF_Label label;
        TopLoc_Location loc;
        bool hasCol = false;
        Quantity_Color col = Quantity_NOC_WHITE;
        int depth = 0;
        int parentTreeIdx = -1;
        int treeDepth = 0;
        std::wstring instName;
    };

    BRep_Builder builder;
    TopoDS_Compound rootComp;
    builder.MakeCompound(rootComp);

    std::vector<Node> stack;
    stack.reserve(256);
    for (int i = freeShapes.Length(); i >= 1; --i) {
        stack.push_back({freeShapes.Value(i), TopLoc_Location(), false, Quantity_NOC_WHITE, 0, -1, 0, L""});
    }

    constexpr int kMaxDepth = 48;
    constexpr size_t kMaxNodes = 250000;
    constexpr size_t kMaxColorEntries = 8000;
    constexpr size_t kMaxParts = 2000;
    size_t visited = 0;
    size_t addedShapes = 0;
    std::unordered_map<std::wstring, int> partNameCounts;

    while (!stack.empty() && visited < kMaxNodes) {
        Node cur = stack.back();
        stack.pop_back();
        ++visited;
        if (cur.label.IsNull() || cur.depth > kMaxDepth) continue;

        Quantity_Color curCol = cur.col;
        bool hasCol = cur.hasCol;
        Quantity_Color ownCol;
        if (QueryXCAFLabelColor(cTool, cur.label, ownCol)) {
            curCol = ownCol;
            hasCol = true;
        }

        std::wstring ownName = ReadXCAFLabelName(cur.label);

        if (XCAFDoc_ShapeTool::IsReference(cur.label)) {
            TopLoc_Location nextLoc = cur.loc * XCAFDoc_ShapeTool::GetLocation(cur.label);
            TDF_Label refLabel;
            if (XCAFDoc_ShapeTool::GetReferredShape(cur.label, refLabel) && !refLabel.IsNull()) {
                std::wstring carryName = !ownName.empty() ? ownName : cur.instName;
                stack.push_back({refLabel, nextLoc, hasCol, curCol, cur.depth + 1, cur.parentTreeIdx, cur.treeDepth, carryName});
            }
            continue;
        }

        if (XCAFDoc_ShapeTool::IsAssembly(cur.label)) {
            NCollection_Sequence<TDF_Label> comps;
            XCAFDoc_ShapeTool::GetComponents(cur.label, comps);
            if (comps.IsEmpty()) continue;

            std::wstring asmLabel = !ownName.empty() ? ownName : cur.instName;
            if (asmLabel.empty()) {
                asmLabel = (cur.parentTreeIdx < 0 && !fallbackRootName.empty())
                               ? fallbackRootName
                               : (L"組件 " + std::to_wstring(outTree.size() + 1));
            }

            int thisTreeIdx = static_cast<int>(outTree.size());
            TreeNode asmNode;
            asmNode.name = asmLabel;
            asmNode.isAssembly = true;
            asmNode.parentIdx = cur.parentTreeIdx;
            asmNode.depth = cur.treeDepth;
            asmNode.partIdx = -1;
            asmNode.expanded = (cur.treeDepth <= 1);
            outTree.push_back(std::move(asmNode));
            if (cur.parentTreeIdx >= 0) {
                outTree[static_cast<size_t>(cur.parentTreeIdx)].children.push_back(thisTreeIdx);
            }

            for (int i = comps.Length(); i >= 1; --i) {
                stack.push_back({comps.Value(i), cur.loc, hasCol, curCol, cur.depth + 1, thisTreeIdx, cur.treeDepth + 1, L""});
            }
            continue;
        }

        TopoDS_Shape s = XCAFDoc_ShapeTool::GetShape(cur.label);
        if (s.IsNull()) continue;

        TopLoc_Location fullLoc = cur.loc * s.Location();
        TopoDS_Shape located = s.Located(fullLoc);
        builder.Add(rootComp, located);
        ++addedShapes;

        if (outParts.size() < kMaxParts) {
            std::wstring partLabel = !ownName.empty() ? ownName : cur.instName;
            if (partLabel.empty()) {
                if (cur.parentTreeIdx < 0 && freeShapes.Length() == 1 && !fallbackRootName.empty()) {
                    partLabel = fallbackRootName;
                } else {
                    std::wostringstream oss;
                    oss << L"Part " << std::setw(3) << std::setfill(L'0') << (outParts.size() + 1);
                    partLabel = oss.str();
                }
            } else {
                int cnt = ++partNameCounts[partLabel];
                if (cnt > 1) {
                    partLabel += L" #" + std::to_wstring(cnt);
                }
            }

            int partIdx = static_cast<int>(outParts.size());
            int nodeIdx = static_cast<int>(outTree.size());
            outParts.push_back({partLabel, located, true, nodeIdx});

            TreeNode leaf;
            leaf.name = partLabel;
            leaf.isAssembly = false;
            leaf.parentIdx = cur.parentTreeIdx;
            leaf.depth = cur.treeDepth;
            leaf.partIdx = partIdx;
            leaf.expanded = false;
            outTree.push_back(std::move(leaf));
            if (cur.parentTreeIdx >= 0) {
                outTree[static_cast<size_t>(cur.parentTreeIdx)].children.push_back(nodeIdx);
            }
        }

        if (hasCol && outColors.size() < kMaxColorEntries) {
            outColors.emplace_back(located, curCol);
        }

        // Individual face / sub-shape color overrides (respecting fullLoc & safe cap)
        if (!cTool.IsNull() && outColors.size() < kMaxColorEntries) {
            NCollection_Sequence<TDF_Label> subLabels;
            XCAFDoc_ShapeTool::GetSubShapes(cur.label, subLabels);
            for (int i = 1; i <= subLabels.Length() && outColors.size() < kMaxColorEntries; ++i) {
                Quantity_Color subCol;
                if (QueryXCAFLabelColor(cTool, subLabels.Value(i), subCol)) {
                    TopoDS_Shape subS = XCAFDoc_ShapeTool::GetShape(subLabels.Value(i));
                    if (!subS.IsNull()) {
                        outColors.emplace_back(subS.Located(fullLoc * subS.Location()), subCol);
                    }
                }
            }
        }
    }

    if (addedShapes == 0) return false;
    PruneAndNormalizeModelTree(outTree, outParts);
    outShape = rootComp;
    return true;
}

static std::wstring StatusToString(IFSelect_ReturnStatus st) {
    switch (st) {
        case IFSelect_RetVoid:  return L"RetVoid (檔案內容為空)";
        case IFSelect_RetDone:  return L"RetDone";
        case IFSelect_RetError: return L"RetError (STEP 語法錯誤)";
        case IFSelect_RetFail:  return L"RetFail (讀取失敗)";
        case IFSelect_RetStop:  return L"RetStop (讀取中斷)";
        default:                return L"未知狀態碼";
    }
}

static void SetLoadingStage(const std::wstring& stage) {
    std::lock_guard<std::mutex> lock(g_app.progressMutex);
    g_app.loadingStageText = stage;
}

static void PostFailMessage(const std::wstring& errText) {
    if (g_app.isClosing.load() || !g_app.hwndMain) return;
    auto* msg = new std::wstring(errText);
    if (!PostMessageW(g_app.hwndMain, WM_STEP_FAILED, reinterpret_cast<WPARAM>(msg), 0)) {
        delete msg;
    }
}

// Lightweight zero-XCAF STEP color extractor directly from STEPControl_Reader's WorkSession
// (works on 400MB+ Creo AP214/AP242 assemblies without building a multi-GB TDocStd_Document!)
static void ExtractStylesFromWorkSession(
    const Handle(XSControl_WorkSession)& ws,
    const TopoDS_Shape& rootShape,
    std::vector<ShapeColorPair>& outColors)
{
    if (ws.IsNull() || rootShape.IsNull()) return;
    Handle(XSControl_TransferReader) tr = ws->TransferReader();
    if (tr.IsNull()) return;
    Handle(Transfer_TransientProcess) tp = tr->TransientProcess();
    if (tp.IsNull()) return;

    STEPConstruct_Styles styles(ws);
    if (!styles.LoadStyles()) return;

    std::unordered_map<const TopoDS_TShape*, Quantity_Color> tshapeColors;
    tshapeColors.reserve(1024);

    auto collectStyle = [&](const Handle(StepVisual_StyledItem)& st) {
        if (st.IsNull()) return;
        Handle(StepVisual_Colour) surfCol, boundCol, curvCol;
        STEPConstruct_RenderingProperties rProps;
        bool isComp = false;
        if (!styles.GetColors(st, surfCol, boundCol, curvCol, rProps, isComp)) return;

        Handle(StepVisual_Colour) chosen = !surfCol.IsNull() ? surfCol : (!boundCol.IsNull() ? boundCol : curvCol);
        if (chosen.IsNull()) return;

        Quantity_Color qCol;
        if (!STEPConstruct_Styles::DecodeColor(chosen, qCol)) return;

        Handle(StepRepr_RepresentationItem) item = st->Item();
        if (item.IsNull()) {
            StepVisual_StyledItemTarget target = st->ItemAP242();
            Handle(StepGeom_GeometricRepresentationItem) gItem = target.GeometricRepresentationItem();
            if (!gItem.IsNull()) {
                item = gItem;
            } else {
                Handle(StepShape_TopologicalRepresentationItem) tItem = target.TopologicalRepresentationItem();
                if (!tItem.IsNull()) item = tItem;
            }
        }
        if (item.IsNull()) return;

        TopoDS_Shape s = STEPConstruct::FindShape(tp, item);
        if (!s.IsNull() && !s.TShape().IsNull()) {
            tshapeColors[s.TShape().get()] = qCol;
        }
    };

    const int nRoot = styles.NbRootStyles();
    for (int i = 1; i <= nRoot; ++i) {
        collectStyle(styles.RootStyle(i));
    }
    const int nLeaf = styles.NbStyles();
    for (int i = 1; i <= nLeaf; ++i) {
        collectStyle(styles.Style(i));
    }

    if (tshapeColors.empty()) return;

    // Iterative walk over located sub-shapes so every assembly instance gets its STEP color
    constexpr size_t kMaxColorEntries = 8000;
    constexpr size_t kMaxVisited = 400000;
    std::vector<TopoDS_Shape> stack;
    stack.reserve(512);
    stack.push_back(rootShape);
    size_t visited = 0;

    while (!stack.empty() && visited < kMaxVisited && outColors.size() < kMaxColorEntries) {
        TopoDS_Shape cur = stack.back();
        stack.pop_back();
        ++visited;
        if (cur.IsNull() || cur.TShape().IsNull()) continue;

        auto it = tshapeColors.find(cur.TShape().get());
        if (it != tshapeColors.end()) {
            outColors.emplace_back(cur, it->second);
        }

        TopAbs_ShapeEnum stype = cur.ShapeType();
        if (stype == TopAbs_COMPOUND || stype == TopAbs_COMPSOLID ||
            stype == TopAbs_SOLID || stype == TopAbs_SHELL) {
            for (TopoDS_Iterator subIt(cur, Standard_True, Standard_True); subIt.More(); subIt.Next()) {
                stack.push_back(subIt.Value());
            }
        }
    }
}

static void ExtractPartNamesFromWorkSession(
    const Handle(XSControl_WorkSession)& ws,
    std::unordered_map<const TopoDS_TShape*, std::wstring>& outNames)
{
    if (ws.IsNull()) return;
    Handle(Interface_InterfaceModel) model = ws->Model();
    Handle(XSControl_TransferReader) tr = ws->TransferReader();
    if (model.IsNull() || tr.IsNull()) return;
    Handle(Transfer_TransientProcess) tp = tr->TransientProcess();
    if (tp.IsNull()) return;

    auto cleanName = [](const Handle(TCollection_HAsciiString)& hStr) -> std::wstring {
        if (hStr.IsNull() || hStr->IsEmpty()) return {};
        std::string s = hStr->ToCString();
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n')) s.pop_back();
        size_t first = 0;
        while (first < s.size() && (s[first] == ' ' || s[first] == '\t')) ++first;
        s = s.substr(first);
        if (s.empty() || s == "NONE" || s == "none" || s == "Open CASCADE STEP translator") return {};
        return Utf8ToWide(s);
    };

    const int nb = model->NbEntities();
    for (int i = 1; i <= nb; ++i) {
        Handle(Standard_Transient) ent = model->Value(i);
        if (ent.IsNull()) continue;

        if (ent->IsKind(STANDARD_TYPE(StepBasic_ProductDefinition))) {
            Handle(StepBasic_ProductDefinition) pd = Handle(StepBasic_ProductDefinition)::DownCast(ent);
            if (!pd.IsNull() && !pd->Formation().IsNull() && !pd->Formation()->OfProduct().IsNull()) {
                std::wstring nm = cleanName(pd->Formation()->OfProduct()->Name());
                if (!nm.empty()) {
                    TopoDS_Shape s = TransferBRep::ShapeResult(tp, pd);
                    if (!s.IsNull() && !s.TShape().IsNull()) {
                        outNames[s.TShape().get()] = nm;
                    }
                }
            }
        } else if (ent->IsKind(STANDARD_TYPE(StepShape_ShapeRepresentation))) {
            Handle(StepShape_ShapeRepresentation) sr = Handle(StepShape_ShapeRepresentation)::DownCast(ent);
            if (!sr.IsNull()) {
                std::wstring nm = cleanName(sr->Name());
                if (!nm.empty()) {
                    TopoDS_Shape s = TransferBRep::ShapeResult(tp, sr);
                    if (!s.IsNull() && !s.TShape().IsNull() && outNames.find(s.TShape().get()) == outNames.end()) {
                        outNames[s.TShape().get()] = nm;
                    }
                }
            }
        } else if (ent->IsKind(STANDARD_TYPE(StepRepr_RepresentationItem))) {
            Handle(StepRepr_RepresentationItem) ri = Handle(StepRepr_RepresentationItem)::DownCast(ent);
            if (!ri.IsNull()) {
                std::wstring nm = cleanName(ri->Name());
                if (!nm.empty()) {
                    TopoDS_Shape s = TransferBRep::ShapeResult(tp, ri);
                    if (!s.IsNull() && !s.TShape().IsNull() && outNames.find(s.TShape().get()) == outNames.end()) {
                        outNames[s.TShape().get()] = nm;
                    }
                }
            }
        }
    }
}

static void CollectPartsFromShape(
    const TopoDS_Shape& rootShape,
    const std::unordered_map<const TopoDS_TShape*, std::wstring>& tshapeNames,
    std::vector<PartEntry>& outParts,
    std::vector<TreeNode>& outTree,
    const std::wstring& fallbackRootName = L"")
{
    outParts.clear();
    outTree.clear();
    if (rootShape.IsNull()) return;

    auto lookupName = [&](const TopoDS_Shape& s) -> std::wstring {
        if (s.IsNull() || s.TShape().IsNull()) return {};
        auto it = tshapeNames.find(s.TShape().get());
        return (it != tshapeNames.end()) ? it->second : std::wstring{};
    };

    struct Frame {
        TopoDS_Shape shape;
        std::wstring inheritedName;
        int depth = 0;
        bool isRoot = false;
        int parentTreeIdx = -1;
        int treeDepth = 0;
    };

    std::vector<Frame> stack;
    stack.reserve(256);
    stack.push_back({rootShape, L"", 0, true, -1, 0});

    constexpr int kMaxDepth = 24;
    constexpr size_t kMaxParts = 2000;
    std::unordered_map<std::wstring, int> nameCounts;

    while (!stack.empty() && outParts.size() < kMaxParts) {
        Frame cur = stack.back();
        stack.pop_back();
        if (cur.shape.IsNull()) continue;

        std::wstring ownName = lookupName(cur.shape);
        std::wstring bestName = !ownName.empty() ? ownName : cur.inheritedName;

        if (cur.shape.ShapeType() == TopAbs_COMPOUND && cur.depth < kMaxDepth) {
            std::vector<TopoDS_Shape> children;
            bool hasCompoundChild = false;
            bool hasNamedChild = false;
            for (TopoDS_Iterator it(cur.shape, Standard_True, Standard_True); it.More(); it.Next()) {
                TopoDS_Shape ch = it.Value();
                if (ch.IsNull()) continue;
                if (ch.ShapeType() == TopAbs_COMPOUND) hasCompoundChild = true;
                if (!lookupName(ch).empty()) hasNamedChild = true;
                children.push_back(ch);
            }

            if (children.empty()) continue;

            // Expand if it's an assembly (has sub-compounds), has named sub-parts, or is the root compound
            bool shouldExpand = cur.isRoot || hasCompoundChild || hasNamedChild ||
                                (ownName.empty() && children.size() > 1 && children.size() <= 64);
            if (shouldExpand) {
                // Unwrap unnamed single-child root wrapper compound cleanly (avoids redundant dummy root)
                if (cur.isRoot && ownName.empty() && children.size() == 1 &&
                    children[0].ShapeType() == TopAbs_COMPOUND) {
                    stack.push_back({children[0], L"", cur.depth + 1, true, cur.parentTreeIdx, cur.treeDepth});
                    continue;
                }

                // Create an Assembly node if this compound represents a real assembly/sub-assembly
                int nextParent = cur.parentTreeIdx;
                int nextTreeDepth = cur.treeDepth;
                bool makeAsmNode = (children.size() > 1) || hasCompoundChild || !ownName.empty();
                if (makeAsmNode) {
                    std::wstring asmLabel = ownName;
                    if (asmLabel.empty()) {
                        asmLabel = (cur.parentTreeIdx < 0 && !fallbackRootName.empty())
                                       ? fallbackRootName
                                       : (L"組件 " + std::to_wstring(outTree.size() + 1));
                    }
                    int thisTreeIdx = static_cast<int>(outTree.size());
                    TreeNode asmNode;
                    asmNode.name = asmLabel;
                    asmNode.isAssembly = true;
                    asmNode.parentIdx = cur.parentTreeIdx;
                    asmNode.depth = cur.treeDepth;
                    asmNode.partIdx = -1;
                    asmNode.expanded = (cur.treeDepth <= 1);
                    outTree.push_back(std::move(asmNode));
                    if (cur.parentTreeIdx >= 0) {
                        outTree[static_cast<size_t>(cur.parentTreeIdx)].children.push_back(thisTreeIdx);
                    }
                    nextParent = thisTreeIdx;
                    nextTreeDepth = cur.treeDepth + 1;
                }

                for (int i = static_cast<int>(children.size()) - 1; i >= 0; --i) {
                    stack.push_back({children[static_cast<size_t>(i)], bestName, cur.depth + 1, false, nextParent, nextTreeDepth});
                }
                continue;
            }
        }

        // Leaf part! Give it a clear, unique display name
        std::wstring label = bestName;
        if (label.empty()) {
            if (cur.parentTreeIdx < 0 && !fallbackRootName.empty() && outParts.empty()) {
                label = fallbackRootName;
            } else {
                std::wostringstream oss;
                oss << L"Part " << std::setw(3) << std::setfill(L'0') << (outParts.size() + 1);
                label = oss.str();
            }
        } else {
            int cnt = ++nameCounts[label];
            if (cnt > 1) {
                label += L" #" + std::to_wstring(cnt);
            }
        }
        int partIdx = static_cast<int>(outParts.size());
        int nodeIdx = static_cast<int>(outTree.size());
        outParts.push_back({label, cur.shape, true, nodeIdx});

        TreeNode leaf;
        leaf.name = label;
        leaf.isAssembly = false;
        leaf.parentIdx = cur.parentTreeIdx;
        leaf.depth = cur.treeDepth;
        leaf.partIdx = partIdx;
        leaf.expanded = false;
        outTree.push_back(std::move(leaf));
        if (cur.parentTreeIdx >= 0) {
            outTree[static_cast<size_t>(cur.parentTreeIdx)].children.push_back(nodeIdx);
        }
    }

    if (outParts.empty()) {
        std::wstring singleName = !fallbackRootName.empty() ? fallbackRootName : L"Part 001";
        outParts.push_back({singleName, rootShape, true, 0});
        outTree.clear();
    }
    PruneAndNormalizeModelTree(outTree, outParts);
}

static void RunStepImportWorker(const std::wstring& wpath) {
    auto t0 = std::chrono::steady_clock::now();
    std::filesystem::path fsPath(wpath);
    std::wstring fileName = fsPath.filename().wstring();
    std::wstring fileStem = fsPath.stem().wstring();
    std::wstring extLow = ToLowerWStr(fsPath.extension().wstring());
    std::string utf8Name = WideToUtf8(fileName);
    std::string utf8Path = WideToUtf8(wpath);

    std::error_code ec;
    uint64_t totalBytes = std::filesystem::file_size(fsPath, ec);
    if (ec || totalBytes == 0) totalBytes = 1;
    const double fileMB = static_cast<double>(totalBytes) / (1024.0 * 1024.0);

    TopoDS_Shape shape;
    std::vector<ShapeColorPair> extractedColors;
    std::vector<PartEntry> extractedParts;
    std::vector<TreeNode> extractedTree;
    std::wstring stageErr;
    bool isMeshOnly = false;

    const bool isIges = (extLow == L".igs" || extLow == L".iges");
    const bool isStl  = (extLow == L".stl");
    const bool is3mf  = (extLow == L".3mf");

    // Helper: direct proven low-RAM STEPControl_Reader + zero-XCAF style & model-tree extractor
    auto runDirectStepLoad = [&](double pStart, double pMid, double pEnd) -> bool {
        bool okRead = false;
        bool openErr = false;
        IFSelect_ReturnStatus rStat = IFSelect_RetFail;
        std::wstring localErr;

        bool safeOk = SafeInvoke([&]() {
            std::ifstream rawFile(fsPath, std::ios::binary);
            if (!rawFile.is_open()) {
                openErr = true;
                return;
            }
            CountingFileBuf countBuf(rawFile, totalBytes, g_app.loadProgress, pStart, pMid);
            std::istream countingStream(&countBuf);

            STEPControl_Reader reader;
            rStat = reader.ReadStream(utf8Name.c_str(), countingStream);
            rawFile.close();
            if (rStat != IFSelect_RetDone) return;
            okRead = true;

            g_app.loadProgress.store(pMid, std::memory_order_relaxed);
            SetLoadingStage(L"轉換幾何");
            Handle(AppProgressIndicator) piTransfer = new AppProgressIndicator(g_app.loadProgress, pMid, pEnd - 0.04);
            reader.TransferRoots(piTransfer->Start());
            shape = reader.OneShape();

            // Extract original STEP colors + Creo assembly-part tree directly from WorkSession
            if (!shape.IsNull()) {
                SetLoadingStage(L"擷取模型樹與色彩");
                SafeInvoke([&]() {
                    ExtractStylesFromWorkSession(reader.WS(), shape, extractedColors);
                });
                SafeInvoke([&]() {
                    std::unordered_map<const TopoDS_TShape*, std::wstring> tshapeNames;
                    ExtractPartNamesFromWorkSession(reader.WS(), tshapeNames);
                    CollectPartsFromShape(shape, tshapeNames, extractedParts, extractedTree, fileStem);
                });
            }
        }, &localErr);

        if (openErr) {
            stageErr = L"無法開啟檔案（請確認檔案存在且未被其他程式鎖定）：\n" + wpath;
            return false;
        }
        if (!okRead) {
            if (!safeOk && !localErr.empty()) {
                stageErr = L"讀取 STEP 時發生例外（已安全攔截）：\n" + localErr;
            } else {
                stageErr = L"STEP 解析失敗 [" + StatusToString(rStat) + L"]：\n" + fileName;
            }
            return false;
        }
        if (!localErr.empty() && stageErr.empty()) stageErr = localErr;
        return !shape.IsNull();
    };

    // -------------------------------------------------------------------------
    // Stage 1 + 2 (2% -> 72%): Multi-format CAD / Mesh Dispatch
    // -------------------------------------------------------------------------
    if (isStl) {
        isMeshOnly = true;
        SetLoadingStage(L"讀取 STL 網格");
        g_app.loadProgress.store(0.15, std::memory_order_relaxed);
        Handle(Poly_Triangulation) tri;
        SafeInvoke([&]() {
            Handle(AppProgressIndicator) piStl = new AppProgressIndicator(g_app.loadProgress, 0.15, 0.65);
            tri = RWStl::ReadFile(utf8Path.c_str(), piStl->Start());
        }, &stageErr);
        if (!tri.IsNull() && tri->NbTriangles() > 0) {
            SetLoadingStage(L"擷取特徵摺線");
            g_app.loadProgress.store(0.70, std::memory_order_relaxed);
            SafeInvoke([&]() {
                shape = idlv::BuildOcctShapeFromTriangulation(tri, 28.0);
            }, &stageErr);
            if (!shape.IsNull()) {
                std::wstring nm = !fileStem.empty() ? fileStem : L"STL_Model";
                extractedParts.push_back({nm, shape, true, 0});
                TreeNode nd;
                nd.name = nm;
                nd.isAssembly = false;
                nd.parentIdx = -1;
                nd.depth = 0;
                nd.partIdx = 0;
                extractedTree.push_back(std::move(nd));
            }
        }
    } else if (is3mf) {
        isMeshOnly = true;
        SetLoadingStage(L"解壓與解析 3MF");
        g_app.loadProgress.store(0.15, std::memory_order_relaxed);
        std::vector<idlv::MeshPartData> meshParts;
        if (idlv::Load3MFFromFile(wpath, meshParts, stageErr) && !meshParts.empty()) {
            SetLoadingStage(L"建立 3MF 幾何與摺線");
            BRep_Builder b;
            TopoDS_Compound rootComp;
            b.MakeCompound(rootComp);

            const bool multiPart = (meshParts.size() > 1);
            if (multiPart) {
                TreeNode rootNd;
                rootNd.name = !fileStem.empty() ? fileStem : L"3MF_Assembly";
                rootNd.isAssembly = true;
                rootNd.parentIdx = -1;
                rootNd.depth = 0;
                rootNd.expanded = true;
                extractedTree.push_back(std::move(rootNd));
            }

            const size_t totalMp = meshParts.size();
            for (size_t i = 0; i < totalMp; ++i) {
                g_app.loadProgress.store(0.30 + 0.58 * (static_cast<double>(i) / static_cast<double>(totalMp)),
                                         std::memory_order_relaxed);
                const auto& mp = meshParts[i];
                TopoDS_Shape ps;
                SafeInvoke([&]() {
                    ps = idlv::BuildOcctShapeFromMeshPart(mp, 28.0);
                });
                if (ps.IsNull()) continue;

                b.Add(rootComp, ps);
                std::wstring pname = Utf8ToWide(mp.name);
                if (pname.empty()) pname = L"Part_" + std::to_wstring(i + 1);

                const int partIdx = static_cast<int>(extractedParts.size());
                const int nodeIdx = static_cast<int>(extractedTree.size());
                extractedParts.push_back({pname, ps, true, nodeIdx});

                TreeNode leaf;
                leaf.name = pname;
                leaf.isAssembly = false;
                leaf.parentIdx = multiPart ? 0 : -1;
                leaf.depth = multiPart ? 1 : 0;
                leaf.partIdx = partIdx;
                extractedTree.push_back(std::move(leaf));
                if (multiPart) {
                    extractedTree[0].children.push_back(nodeIdx);
                }

                if (mp.hasColor) {
                    extractedColors.emplace_back(
                        ps, Quantity_Color(mp.r / 255.0, mp.g / 255.0, mp.b / 255.0, Quantity_TOC_sRGB));
                }
            }
            if (!extractedParts.empty()) {
                shape = rootComp;
                PruneAndNormalizeModelTree(extractedTree, extractedParts);
            }
        }
    } else if (isIges) {
        SetLoadingStage(L"讀取 IGES");
        g_app.loadProgress.store(0.10, std::memory_order_relaxed);
        std::wstring igesErr;
        SafeInvoke([&]() {
            IGESCAFControl_Reader cafIges;
            cafIges.SetColorMode(true);
            cafIges.SetNameMode(true);
            if (cafIges.ReadFile(utf8Path.c_str()) == IFSelect_RetDone) {
                g_app.loadProgress.store(0.38, std::memory_order_relaxed);
                SetLoadingStage(L"轉換 IGES 幾何與色彩");
                Handle(TDocStd_Document) doc = new TDocStd_Document("MDTV-XCAF");
                XCAFDoc_DocumentTool::Set(doc->Main());
                Handle(AppProgressIndicator) piIges = new AppProgressIndicator(g_app.loadProgress, 0.38, 0.68);
                if (cafIges.Transfer(doc, piIges->Start())) {
                    ExtractXCAFShapesAndColors(doc, shape, extractedColors, extractedParts, extractedTree, fileStem);
                }
            }
        }, &igesErr);
        if (shape.IsNull()) {
            SafeInvoke([&]() {
                IGESControl_Reader rawIges;
                if (rawIges.ReadFile(utf8Path.c_str()) == IFSelect_RetDone) {
                    g_app.loadProgress.store(0.45, std::memory_order_relaxed);
                    Handle(AppProgressIndicator) piIges = new AppProgressIndicator(g_app.loadProgress, 0.45, 0.70);
                    rawIges.TransferRoots(piIges->Start());
                    shape = rawIges.OneShape();
                }
            }, &stageErr);
            if (shape.IsNull() && stageErr.empty()) stageErr = igesErr;
        }
    } else if (fileMB > 60.0) {
        if (!runDirectStepLoad(0.02, 0.40, 0.72) && shape.IsNull()) {
            g_app.isLoading = false;
            PostFailMessage(stageErr.empty()
                ? (L"此 STEP 檔未包含可顯示的 3D 幾何實體：\n" + fileName)
                : stageErr);
            return;
        }
    } else {
        bool parsedOk = false;
        IFSelect_ReturnStatus readStatus = IFSelect_RetFail;
        bool openFailed = false;
        std::wstring xcafErr;

        {
            bool stepSafe = SafeInvoke([&]() {
                std::ifstream rawFile(fsPath, std::ios::binary);
                if (!rawFile.is_open()) {
                    openFailed = true;
                    return;
                }

                CountingFileBuf countBuf(rawFile, totalBytes, g_app.loadProgress, 0.02, 0.40);
                std::istream countingStream(&countBuf);

                STEPCAFControl_Reader cafReader;
                cafReader.SetColorMode(true);
                cafReader.SetNameMode(true);
                cafReader.SetLayerMode(false);
                cafReader.SetPropsMode(false);
                cafReader.SetMetaMode(false);
                cafReader.SetProductMetaMode(false);
                cafReader.SetSHUOMode(false);
                cafReader.SetGDTMode(false);
                cafReader.SetMatMode(false);
                cafReader.SetViewMode(false);

                readStatus = cafReader.ReadStream(utf8Name.c_str(), countingStream);
                rawFile.close();
                if (readStatus != IFSelect_RetDone) return;
                parsedOk = true;

                g_app.loadProgress.store(0.40, std::memory_order_relaxed);
                SetLoadingStage(L"轉換幾何與顏色");

                SafeInvoke([&]() {
                    Handle(TDocStd_Document) doc = new TDocStd_Document("MDTV-XCAF");
                    XCAFDoc_DocumentTool::Set(doc->Main());
                    Handle(AppProgressIndicator) piTransfer = new AppProgressIndicator(g_app.loadProgress, 0.40, 0.68);
                    bool okXcaf = cafReader.Transfer(doc, piTransfer->Start());
                    if (okXcaf) {
                        SetLoadingStage(L"擷取模型樹與色彩");
                        ExtractXCAFShapesAndColors(doc, shape, extractedColors, extractedParts, extractedTree, fileStem);
                        if (!shape.IsNull() && extractedParts.empty()) {
                            std::unordered_map<const TopoDS_TShape*, std::wstring> tshapeNames;
                            ExtractPartNamesFromWorkSession(cafReader.Reader().WS(), tshapeNames);
                            CollectPartsFromShape(shape, tshapeNames, extractedParts, extractedTree, fileStem);
                        }
                    }
                }, &xcafErr);
            }, &stageErr);

            if (openFailed) {
                g_app.isLoading = false;
                PostFailMessage(L"無法開啟檔案（請確認檔案存在且未被其他程式鎖定）：\n" + wpath);
                return;
            }
            if (!parsedOk) {
                g_app.isLoading = false;
                if (!stepSafe && !stageErr.empty()) {
                    PostFailMessage(L"讀取 STEP 時發生例外（已安全攔截）：\n" + stageErr);
                } else {
                    PostFailMessage(L"STEP 解析失敗 [" + StatusToString(readStatus) + L"]：\n" + fileName);
                }
                return;
            }
        } // <-- cafReader freed before any fallback!

        // Unconditional clean fallback if XCAF yielded an empty shape for any reason
        if (shape.IsNull()) {
            extractedColors.clear();
            extractedParts.clear();
            extractedTree.clear();
            SetLoadingStage(L"安全模式讀取");
            g_app.loadProgress.store(0.25, std::memory_order_relaxed);
            runDirectStepLoad(0.25, 0.50, 0.72);
            if (shape.IsNull() && !xcafErr.empty() && stageErr.empty()) {
                stageErr = xcafErr;
            }
        }
    }

    if (shape.IsNull()) {
        g_app.isLoading = false;
        PostFailMessage(L"此 STEP 檔未包含可顯示的 3D 幾何實體：\n" + fileName +
                        (stageErr.empty() ? L"" : (L"\n詳細資訊：" + stageErr)));
        return;
    }

    if (extractedParts.empty()) {
        std::unordered_map<const TopoDS_TShape*, std::wstring> emptyNames;
        CollectPartsFromShape(shape, emptyNames, extractedParts, extractedTree, fileStem);
    }

    // Compute bounding box and adaptive deflection: tight enough to prevent thin-wall curved shell
    // chordal sag ("碎面") while MinSize keeps tiny screws fast and memory-safe on 400MB+ assemblies
    double x1 = 0, y1 = 0, z1 = 0, x2 = 0, y2 = 0, z2 = 0;
    double diag = 100.0;
    double linDefl = 0.20;
    double angDefl = (fileMB > 100.0) ? 0.25 : ((fileMB > 20.0) ? 0.22 : 0.18);
    gp_Pnt center(0.0, 0.0, 0.0);

    SafeInvoke([&]() {
        Bnd_Box bbox;
        BRepBndLib::Add(shape, bbox);
        if (!bbox.IsVoid()) {
            bbox.Get(x1, y1, z1, x2, y2, z2);
            center = gp_Pnt((x1 + x2) * 0.5, (y1 + y2) * 0.5, (z1 + z2) * 0.5);
            double dx = x2 - x1, dy = y2 - y1, dz = z2 - z1;
            double d = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (d > 1e-6) {
                diag = d;
                if (fileMB > 100.0) {
                    linDefl = std::clamp(diag * 0.00045, 0.0002, 0.95);
                } else if (fileMB > 20.0) {
                    linDefl = std::clamp(diag * 0.00038, 0.00015, 0.70);
                } else {
                    linDefl = std::clamp(diag * 0.00030, 0.0001, 0.45);
                }
            }
        }
    });

    const double meshMinSize = std::clamp(linDefl * 0.45, diag * 0.00015, 0.10);

    // Stage 3 (72% -> 98%): Adaptive multi-threaded meshing (skip for already-triangulated STL/3MF!)
    if (!isMeshOnly) {
        g_app.loadProgress.store(0.72, std::memory_order_relaxed);
        SetLoadingStage(L"建立網格");

        std::wstring meshErr;
        bool meshOk = SafeInvoke([&]() {
            Handle(AppProgressIndicator) piMesh = new AppProgressIndicator(g_app.loadProgress, 0.72, 0.98);
            BRepMesh_IncrementalMesh mesher;
            mesher.SetShape(shape);
            mesher.ChangeParameters().Deflection = linDefl;
            mesher.ChangeParameters().Relative = Standard_False;
            mesher.ChangeParameters().Angle = angDefl;
            mesher.ChangeParameters().MinSize = meshMinSize;
            mesher.ChangeParameters().InParallel = Standard_True;
            mesher.Perform(piMesh->Start());
        }, &meshErr);

        if (!meshOk) {
            // Fallback: memory-friendly single-threaded coarser triangulation
            SetLoadingStage(L"安全網格重建");
            g_app.loadProgress.store(0.78, std::memory_order_relaxed);
            meshOk = SafeInvoke([&]() {
                Handle(AppProgressIndicator) piMesh = new AppProgressIndicator(g_app.loadProgress, 0.78, 0.98);
                BRepMesh_IncrementalMesh mesher;
                mesher.SetShape(shape);
                mesher.ChangeParameters().Deflection = linDefl * 2.0;
                mesher.ChangeParameters().Relative = Standard_False;
                mesher.ChangeParameters().Angle = 0.40;
                mesher.ChangeParameters().MinSize = std::clamp(linDefl * 0.8, diag * 0.0003, 0.20);
                mesher.ChangeParameters().InParallel = Standard_False;
                mesher.Perform(piMesh->Start());
            }, &meshErr);
        }

        if (!meshOk) {
            g_app.isLoading = false;
            PostFailMessage(L"建立 3D 網格時記憶體不足或發生例外（程式已安全保護）：\n" + meshErr);
            return;
        }
    }

    g_app.loadProgress.store(1.0, std::memory_order_relaxed);

    auto t1 = std::chrono::steady_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();

    auto* res = new LoadedStepResult();
    res->shape = shape;
    res->colors = std::move(extractedColors);
    res->parts = std::move(extractedParts);
    res->treeNodes = std::move(extractedTree);
    res->fileName = fileName;
    res->elapsedSec = sec;
    res->sizeX = x2 - x1;
    res->sizeY = y2 - y1;
    res->sizeZ = z2 - z1;
    res->center = center;
    res->isMeshOnly = isMeshOnly;

    g_app.isLoading = false;
    if (g_app.isClosing.load() ||
        !PostMessageW(g_app.hwndMain, WM_STEP_LOADED, reinterpret_cast<WPARAM>(res), 0)) {
        delete res;
    }
}

static DWORD WINAPI StepLoaderThreadProc(LPVOID param) {
    auto* pathPtr = static_cast<std::wstring*>(param);
    if (!pathPtr) {
        g_app.isLoading = false;
        return 0;
    }
    std::wstring wpath = std::move(*pathPtr);
    delete pathPtr;

    std::wstring fatalErr;
    bool ok = SafeInvoke([&]() {
        RunStepImportWorker(wpath);
    }, &fatalErr);

    if (!ok) {
        g_app.isLoading = false;
        PostFailMessage(L"匯入 3D 檔案時發生非預期錯誤（已安全攔截，程式不會關閉）：\n" + fatalErr);
    }
    return 0;
}

void LoadStepAsync(std::wstring wpath) {
    if (g_app.isLoading.exchange(true)) return;

    std::wstring ext = ToLowerWStr(std::filesystem::path(wpath).extension().wstring());
    std::wstring fmtTag = L"STEP";
    if (ext == L".igs" || ext == L".iges") fmtTag = L"IGES";
    else if (ext == L".stl") fmtTag = L"STL";
    else if (ext == L".3mf") fmtTag = L"3MF";

    g_app.loadStartTime = std::chrono::steady_clock::now();
    g_app.loadProgress.store(0.02, std::memory_order_relaxed);
    g_app.loadAnimTick = 0;
    SetLoadingStage(L"讀取 " + fmtTag);
    SetStatusBadge(true, L"載入中 · 讀取 " + fmtTag + L" (0.0s)", true);
    SetTimer(g_app.hwndMain, TIMER_LOAD_TICK, 85, nullptr);

    auto* pathCopy = new std::wstring(std::move(wpath));
    // Explicit 16 MB thread stack prevents Windows 1MB stack overflow on deep CAD assemblies!
    HANDLE hThread = CreateThread(nullptr, 16 * 1024 * 1024, StepLoaderThreadProc, pathCopy, 0, nullptr);
    if (hThread) {
        CloseHandle(hThread);
    } else {
        delete pathCopy;
        g_app.isLoading = false;
        KillTimer(g_app.hwndMain, TIMER_LOAD_TICK);
        PostFailMessage(L"無法建立背景載入執行緒。");
    }
}

void OpenStepDialog() {
    wchar_t filename[4096] = L"";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwndMain;
    ofn.lpstrFilter =
        L"所有支援的 3D 模型 (*.stp;*.step;*.igs;*.iges;*.stl;*.3mf)\0*.stp;*.step;*.igs;*.iges;*.stl;*.3mf\0"
        L"STEP 檔案 (*.stp;*.step)\0*.stp;*.step\0"
        L"IGES 檔案 (*.igs;*.iges)\0*.igs;*.iges\0"
        L"STL 網格 (*.stl)\0*.stl\0"
        L"3MF 模型 (*.3mf)\0*.3mf\0"
        L"所有檔案 (*.*)\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = 4096;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        LoadStepAsync(filename);
    }
}

struct VectorExportTask {
    std::wstring filePath;
    idlv::VectorExportFormat fmt = idlv::VectorExportFormat::SVG;
    std::vector<TopoDS_Shape> visibleShapes;
    idlv::CameraSnapshot camSnap;
    idlv::VectorExportOptions opts;
    bool preferPolyAlgo = false;
};

static void SetVectorExportStage(double progress01, const wchar_t* stage) {
    g_app.vecExportProgress.store(std::clamp(progress01, 0.0, 1.0), std::memory_order_relaxed);
    if (stage) {
        std::lock_guard<std::mutex> lock(g_app.vecExportMutex);
        g_app.vecExportStageText = stage;
    }
}

static DWORD WINAPI VectorExportThreadProc(LPVOID param) {
    auto* task = static_cast<VectorExportTask*>(param);
    if (!task) {
        g_app.isExportingVector = false;
        return 0;
    }

    auto t0 = std::chrono::steady_clock::now();
    auto* done = new VectorExportDoneResult();
    done->fmt = task->fmt;
    done->filePath = task->filePath;

    std::wstring fatalErr;
    bool safeOk = SafeInvoke([&]() {
        idlv::VectorScene scene;
        std::wstring hlrErr;
        bool wasCanceled = false;
        idlv::VectorProgressFn progCb = [](double p, const wchar_t* stage) {
            SetVectorExportStage(p * 0.95, stage);
        };
        if (!idlv::ExtractVectorSceneHLR(
                task->visibleShapes, task->camSnap, task->preferPolyAlgo,
                scene, hlrErr, progCb, &g_app.cancelVectorExport, &wasCanceled)) {
            done->ok = false;
            done->canceled = wasCanceled || g_app.cancelVectorExport.load(std::memory_order_relaxed);
            done->errorMsg = hlrErr;
            return;
        }
        if (g_app.cancelVectorExport.load(std::memory_order_relaxed)) {
            done->ok = false;
            done->canceled = true;
            return;
        }
        SetVectorExportStage(0.97, L"寫入向量檔案...");
        std::wstring saveErr;
        if (!idlv::SaveVectorToFile(task->filePath, task->fmt, scene, task->opts, saveErr)) {
            done->ok = false;
            done->errorMsg = saveErr;
            return;
        }
        SetVectorExportStage(1.0, L"向量匯出完成");
        done->ok = true;
        done->segCount = scene.TotalSegments();
    }, &fatalErr);

    if (!safeOk && !done->ok && !done->canceled) {
        done->errorMsg = L"向量線稿運算發生例外（已安全攔截）：\n" + fatalErr;
    }
    auto t1 = std::chrono::steady_clock::now();
    done->elapsedSec = std::chrono::duration<double>(t1 - t0).count();

    delete task;
    g_app.isExportingVector = false;
    g_app.cancelVectorExport = false;
    if (g_app.isClosing.load() ||
        !PostMessageW(g_app.hwndMain, WM_VECTOR_EXPORT_DONE, reinterpret_cast<WPARAM>(done), 0)) {
        delete done;
    }
    return 0;
}

void StartVectorExportDialog(idlv::VectorExportFormat fmt) {
    if (g_app.isLoading.load() || g_app.isExportingVector.load()) {
        SetStatusBadge(true, L"目前正在處理中，請稍候...", true);
        return;
    }
    if (g_app.view.IsNull() || g_app.view->Camera().IsNull()) return;

    std::vector<TopoDS_Shape> visShapes;
    for (const auto& p : g_app.parts) {
        if (p.visible && !p.shape.IsNull()) {
            visShapes.push_back(p.shape);
        }
    }
    if (visShapes.empty() && !g_app.fullShape.IsNull()) {
        visShapes.push_back(g_app.fullShape);
    }
    if (visShapes.empty()) {
        SetStatusBadge(false, L"畫面上目前沒有顯示中的零件可匯出", true);
        return;
    }

    wchar_t filename[4096] = {};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwndMain;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = 4096;
    ofn.Flags = OFN_OVERWRITEPROMPT;

    const wchar_t* fmtName = L"SVG";
    if (fmt == idlv::VectorExportFormat::SVG) {
        wcscpy_s(filename, L"ID_LineArt_Vector.svg");
        ofn.lpstrFilter = L"SVG 向量線稿 (*.svg)\0*.svg\0";
        ofn.lpstrDefExt = L"svg";
        fmtName = L"SVG";
    } else if (fmt == idlv::VectorExportFormat::PDF) {
        wcscpy_s(filename, L"ID_LineArt_Vector.pdf");
        ofn.lpstrFilter = L"PDF 向量圖檔 (*.pdf)\0*.pdf\0";
        ofn.lpstrDefExt = L"pdf";
        fmtName = L"PDF";
    } else {
        wcscpy_s(filename, L"ID_LineArt_Vector.dxf");
        ofn.lpstrFilter = L"DXF 工程向量 (*.dxf)\0*.dxf\0";
        ofn.lpstrDefExt = L"dxf";
        fmtName = L"DXF";
    }

    if (!GetSaveFileNameW(&ofn)) return;

    if (g_app.isExportingVector.exchange(true)) return;
    g_app.cancelVectorExport = false;
    g_app.vecExportProgress.store(0.01, std::memory_order_relaxed);
    g_app.vecExportStartTime = std::chrono::steady_clock::now();
    g_app.loadAnimTick = 0;
    {
        std::lock_guard<std::mutex> lock(g_app.vecExportMutex);
        g_app.vecExportFmtLabel = fmtName;
        g_app.vecExportStageText = L"準備幾何資料...";
    }

    auto* task = new VectorExportTask();
    task->filePath = filename;
    task->fmt = fmt;
    task->visibleShapes = std::move(visShapes);
    task->camSnap = idlv::CaptureCameraSnapshot(g_app.view->Camera());
    if (g_app.sectionMode) {
        double nx = 0.0, ny = 0.0, nz = 0.0, cd = 0.0, posMm = 0.0;
        GetActiveSectionPlaneEq(nx, ny, nz, cd, posMm);
        task->camSnap.hasClipPlane = true;
        task->camSnap.clipNx = nx;
        task->camSnap.clipNy = ny;
        task->camSnap.clipNz = nz;
        task->camSnap.clipD  = cd;
    }
    task->opts.outerWidthPx = g_app.lineArtMode ? std::max(0.5f, g_app.outerWidth) : 1.8f;
    task->opts.innerWidthPx = g_app.lineArtMode ? std::max(0.2f, g_app.innerWidth) : 0.8f;
    task->opts.transparentBg = (g_app.transparentExport || g_app.pureLineArtExport);
    const ViewportBgSpec& bgSp = GetViewportBgSpec(g_app.bgPreset);
    task->opts.bgR = bgSp.topR;
    task->opts.bgG = bgSp.topG;
    task->opts.bgB = bgSp.topB;
    task->preferPolyAlgo = g_app.isMeshOnlyModel;

    SetStatusBadge(true, std::wstring(L"匯出 ") + fmtName + L" · 準備幾何資料...", true);
    if (g_app.hwndMain) {
        SetTimer(g_app.hwndMain, TIMER_VEC_EXPORT_TICK, 80, nullptr);
    }

    HANDLE hThread = CreateThread(nullptr, 16 * 1024 * 1024, VectorExportThreadProc, task, 0, nullptr);
    if (hThread) {
        CloseHandle(hThread);
    } else {
        if (g_app.hwndMain) KillTimer(g_app.hwndMain, TIMER_VEC_EXPORT_TICK);
        delete task;
        g_app.isExportingVector = false;
        SetStatusBadge(false, L"無法建立向量匯出執行緒", true);
    }
}

void SaveScreenshotDialog() {
    if (g_app.view.IsNull() || !g_app.hwndViewGL) return;

    wchar_t filename[4096] = L"ID_LineArt_OCCT.png";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwndMain;
    ofn.lpstrFilter = L"PNG 圖片 (*.png)\0*.png\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = 4096;
    ofn.lpstrDefExt = L"png";
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (!GetSaveFileNameW(&ofn)) return;

    RECT rc;
    GetClientRect(g_app.hwndViewGL, &rc);
    int baseW = std::max(100, static_cast<int>(rc.right - rc.left));
    int baseH = std::max(100, static_cast<int>(rc.bottom - rc.top));

    // Always export at 2x high resolution (clamped safely to 4096px max dimension)
    float scale = 2.0f;
    if (baseW * scale > 4096.0f) scale = 4096.0f / static_cast<float>(baseW);
    if (baseH * scale > 4096.0f) scale = std::min(scale, 4096.0f / static_cast<float>(baseH));
    scale = std::max(1.0f, scale);

    int expW = static_cast<int>(std::lround(baseW * scale));
    int expH = static_cast<int>(std::lround(baseH * scale));

    SetStatusBadge(true, L"高解析 PNG (1/3) 擷取 3D 畫面...", true);
    HCURSOR prevCur = SetCursor(LoadCursor(nullptr, IDC_WAIT));

    const bool doPureLineArt = g_app.pureLineArtExport;
    const bool needTempPureWhite = doPureLineArt && (g_app.showStepColors || g_app.enableShading || (g_app.sectionMode && g_app.sectionCapping && HasVisibleTranslucentPart()));
    const bool savedStepColors = g_app.showStepColors;
    const bool savedShading = g_app.enableShading;

    std::vector<uint8_t> expBeauty;
    std::vector<float> expInnerInk;
    std::vector<uint8_t> expObjMask;
    std::vector<float> expDepth;
    std::vector<float> expNormZ;
    std::vector<uint8_t> expTransAlpha;
    bool expHasDepth = false;

    const bool wantTransBg = g_app.transparentExport || doPureLineArt;
    const bool anyTrans = HasVisibleTranslucentPart();
    const bool keepRealBg = anyTrans && !wantTransBg;

    bool okCap = false;
    bool okSave = false;
    std::wstring expErr;
    bool safeOk = SafeInvoke([&]() {
        if (needTempPureWhite) {
            g_app.showStepColors = false;
            g_app.enableShading = false;
            SetSectionCappingPureWhiteOverride(true);
            ApplyShapeAppearance(true, false);
        }

        okCap = CaptureBeautyAndDepthNormal(
            expW, expH, scale, expBeauty, expInnerInk, expObjMask, expDepth, expNormZ, expHasDepth,
            keepRealBg, (anyTrans && wantTransBg && !doPureLineArt) ? &expTransAlpha : nullptr);

        if (needTempPureWhite) {
            g_app.showStepColors = savedStepColors;
            g_app.enableShading = savedShading;
            SetSectionCappingPureWhiteOverride(false);
            ApplyShapeAppearance(true, false);
        }

        if (!okCap) return;

        SetStatusBadge(true, L"高解析 PNG (2/3) 合成輪廓線稿...", true);

        std::vector<float> expOuterDist, expOuterWeight, expIntSilDist, expInnerDist;
        std::vector<int> expOuterNearest, expOuterSeeds;
        const float effOuterW = g_app.lineArtMode
                                    ? g_app.outerWidth
                                    : (doPureLineArt ? 1.0f : 0.0f);
        const float effInnerW = g_app.lineArtMode ? g_app.innerWidth : 1.0f;
        const OuterLineStyle effOuterStyle = g_app.lineArtMode ? g_app.outerStyle : OuterLineStyle::Uniform;

        if (effOuterW > 0.05f) {
            ComputeOuterSilhouetteData(expW, expH, expObjMask, expOuterDist, expOuterNearest, expOuterSeeds);
            ComputeOuterStyleWeights(expW, expH, expObjMask, expDepth, expHasDepth, expOuterSeeds, effOuterStyle, expOuterWeight);
        }

        std::vector<uint8_t> expBGRA;
        CompositeLineArtBGRA(
            expW, expH,
            true, expBeauty,
            expInnerInk, expInnerDist,
            expObjMask,
            expOuterDist, expOuterNearest, expOuterWeight,
            false, expIntSilDist,
            effOuterW * scale, effInnerW * scale,
            1.0f,
            wantTransBg,
            expBGRA,
            doPureLineArt,
            keepRealBg,
            expTransAlpha.empty() ? nullptr : &expTransAlpha);

        SetStatusBadge(true, L"高解析 PNG (3/3) 寫入檔案...", true);
        okSave = SaveBGRAtoPNG(filename, expW, expH, expBGRA.data());
    }, &expErr);

    // Ensure original display flags are always restored even if an exception occurred
    if (needTempPureWhite) {
        SetSectionCappingPureWhiteOverride(false);
        if (g_app.showStepColors != savedStepColors || g_app.enableShading != savedShading) {
            g_app.showStepColors = savedStepColors;
            g_app.enableShading = savedShading;
            ApplyShapeAppearance(true, false);
        }
    }

    SetCursor(prevCur);

    if (!safeOk || !okCap) {
        SetStatusBadge(false, L"匯出失敗", true);
        std::wstring msg = L"無法擷取高解析 3D 畫面，請稍微縮小視窗後再試。";
        if (!expErr.empty()) msg += L"\n詳細資訊：" + expErr;
        ShowThemedNoticeDialog(g_app.hwndMain, L"ID LineViewer OCCT", L"匯出失敗", msg, true);
        return;
    }

    if (okSave) {
        std::wostringstream oss;
        oss << L"已匯出 (" << expW << L"×" << expH << L")";
        SetStatusBadge(false, oss.str(), true);

        std::wstring modeDesc = doPureLineArt
                                    ? L"純線稿無底色（僅保留黑線）"
                                    : (g_app.transparentExport
                                           ? L"去背透明底"
                                           : (std::wstring(L"背景（") + GetViewportBgSpec(g_app.bgPreset).label + L"）"));
        std::wostringstream msg;
        msg << L"解析度：" << expW << L" × " << expH << L"（高解析）"
            << L"\n格式：" << modeDesc
            << L"\n檔名：" << std::filesystem::path(filename).filename().wstring();
        ShowThemedNoticeDialog(g_app.hwndMain, L"ID LineViewer OCCT", L"PNG 線稿已儲存完成！", msg.str(), false);
    } else {
        SetStatusBadge(false, L"寫入 PNG 失敗", true);
        ShowThemedNoticeDialog(g_app.hwndMain, L"ID LineViewer OCCT", L"寫入 PNG 檔案失敗",
                               L"請確認目標資料夾具有寫入權限，或檔案未被其他程式鎖定。", true);
    }
}

void CopyCurrentViewToClipboard(CopyMode mode) {
    if (g_app.isLoading.load()) {
        SetStatusBadge(true, L"模型載入中，請稍候...", true);
        return;
    }
    if (g_app.view.IsNull() || !g_app.hwndViewGL) return;

    RECT rc;
    GetClientRect(g_app.hwndViewGL, &rc);
    int baseW = std::max(100, static_cast<int>(rc.right - rc.left));
    int baseH = std::max(100, static_cast<int>(rc.bottom - rc.top));

    const bool doPureLineArt = (mode == CopyMode::PureLineArt);
    const bool doTransparent = (mode == CopyMode::TransparentPng || mode == CopyMode::PureLineArt);
    const bool needTempPureWhite = doPureLineArt && (g_app.showStepColors || g_app.enableShading || (g_app.sectionMode && g_app.sectionCapping && HasVisibleTranslucentPart()));
    const bool savedStepColors = g_app.showStepColors;
    const bool savedShading = g_app.enableShading;
    const float effOuterW = g_app.lineArtMode
                                ? g_app.outerWidth
                                : (doPureLineArt ? 1.0f : 0.0f);
    const float effInnerW = g_app.lineArtMode ? g_app.innerWidth : 1.0f;
    const OuterLineStyle effOuterStyle = g_app.lineArtMode ? g_app.outerStyle : OuterLineStyle::Uniform;

    const wchar_t* busyMsg = doPureLineArt
                                 ? L"正在複製純線稿到剪貼簿..."
                                 : (doTransparent ? L"正在複製去背 PNG 到剪貼簿..." : L"正在複製高畫質圖片到剪貼簿...");
    SetStatusBadge(true, busyMsg, true);
    HCURSOR prevCur = SetCursor(LoadCursor(nullptr, IDC_WAIT));

    bool okCopy = false;
    int copyW = baseW;
    int copyH = baseH;
    std::wstring err;

    bool safeOk = SafeInvoke([&]() {
        const bool anyTrans = HasVisibleTranslucentPart();
        // Fast path: reuse cached 2x2 SSAA buffers directly when in Line-Art mode and compatible
        if (g_app.lineArtMode && !needTempPureWhite &&
            !(doTransparent && (g_app.cachedBeautyHasActualBg || anyTrans)) &&
            g_app.hasComposite && g_app.cachedSS == 2 &&
            !g_app.cachedBeautyRGB.empty() && !g_app.cachedObjMask.empty() &&
            g_app.cachedRenderW > 0 && g_app.cachedRenderH > 0)
        {
            copyW = g_app.cachedRenderW;
            copyH = g_app.cachedRenderH;
            std::vector<uint8_t> hiBGRA;
            CompositeLineArtBGRA(
                copyW, copyH,
                true,
                g_app.cachedBeautyRGB,
                g_app.cachedInnerInk, g_app.cachedInnerDist,
                g_app.cachedObjMask,
                g_app.cachedOuterDist, g_app.cachedOuterNearest, g_app.cachedOuterWeight,
                false, g_app.cachedIntSilDist,
                effOuterW * 2.0f, effInnerW * 2.0f,
                1.0f,
                doTransparent,
                hiBGRA,
                doPureLineArt,
                g_app.cachedBeautyHasActualBg);
            okCopy = CopyBGRAtoClipboardForPPT(g_app.hwndMain, copyW, copyH, hiBGRA.data());
            return;
        }

        // High-res native GPU render path (2x up to 3200px for razor-sharp pasting!)
        float scale = 2.0f;
        if (baseW * scale > 3200.0f) scale = 3200.0f / static_cast<float>(baseW);
        if (baseH * scale > 3200.0f) scale = std::min(scale, 3200.0f / static_cast<float>(baseH));
        scale = std::max(1.0f, scale);
        copyW = static_cast<int>(std::lround(baseW * scale));
        copyH = static_cast<int>(std::lround(baseH * scale));

        if (needTempPureWhite) {
            g_app.showStepColors = false;
            g_app.enableShading = false;
            SetSectionCappingPureWhiteOverride(true);
            ApplyShapeAppearance(true, false);
        }

        std::vector<uint8_t> expBeauty, expObjMask, expBGRA, expTransAlpha;
        std::vector<float> expInnerInk, expDepth, expNormZ;
        bool expHasDepth = false;
        const bool keepRealBg = anyTrans && !doTransparent;

        bool capOk = CaptureBeautyAndDepthNormal(
            copyW, copyH, scale, expBeauty, expInnerInk, expObjMask, expDepth, expNormZ, expHasDepth,
            keepRealBg, (anyTrans && doTransparent && !doPureLineArt) ? &expTransAlpha : nullptr);

        if (needTempPureWhite) {
            g_app.showStepColors = savedStepColors;
            g_app.enableShading = savedShading;
            SetSectionCappingPureWhiteOverride(false);
            ApplyShapeAppearance(true, false);
        }

        if (!capOk) return;

        std::vector<float> expOuterDist, expOuterWeight, expIntSilDist, expInnerDist;
        std::vector<int> expOuterNearest, expOuterSeeds;

        if (effOuterW > 0.05f) {
            ComputeOuterSilhouetteData(copyW, copyH, expObjMask, expOuterDist, expOuterNearest, expOuterSeeds);
            ComputeOuterStyleWeights(copyW, copyH, expObjMask, expDepth, expHasDepth, expOuterSeeds, effOuterStyle, expOuterWeight);
        }

        CompositeLineArtBGRA(
            copyW, copyH,
            true, expBeauty,
            expInnerInk, expInnerDist,
            expObjMask,
            expOuterDist, expOuterNearest, expOuterWeight,
            false, expIntSilDist,
            effOuterW * scale, effInnerW * scale,
            1.0f,
            doTransparent,
            expBGRA,
            doPureLineArt,
            keepRealBg,
            expTransAlpha.empty() ? nullptr : &expTransAlpha);

        okCopy = CopyBGRAtoClipboardForPPT(g_app.hwndMain, copyW, copyH, expBGRA.data());
    }, &err);

    if (needTempPureWhite) {
        SetSectionCappingPureWhiteOverride(false);
        if (g_app.showStepColors != savedStepColors || g_app.enableShading != savedShading) {
            g_app.showStepColors = savedStepColors;
            g_app.enableShading = savedShading;
            ApplyShapeAppearance(true, false);
        }
    }

    SetCursor(prevCur);

    if (safeOk && okCopy) {
        g_app.copyFeedbackActive = true;
        g_app.copyFeedbackLabel = doPureLineArt
                                      ? L"已複製線稿!"
                                      : (doTransparent ? L"已複製去背!" : L"已複製圖片!");
        SetTimer(g_app.hwndMain, TIMER_COPY_FEEDBACK, 1800, nullptr);
        const wchar_t* donePrefix = doPureLineArt
                                        ? L"已複製純線稿到剪貼簿"
                                        : (doTransparent ? L"已複製去背 PNG 到剪貼簿" : L"已複製圖片到剪貼簿");
        std::wostringstream oss;
        oss << donePrefix << L" (" << copyW << L"×" << copyH << L")";
        SetStatusBadge(false, oss.str(), true);
        RepaintTopBarNow();
    } else {
        SetStatusBadge(false, L"複製到剪貼簿失敗", true);
    }
}

// -----------------------------------------------------------------------------
// Creo-Style 3D Navigation + Exact Click-Point 3D Pivot Rotation
// -----------------------------------------------------------------------------

static gp_Pnt PickRotationPivot(int x, int y) {
    if (!g_app.context.IsNull() && !g_app.view.IsNull()) {
        try {
            const Handle(SelectMgr_ViewerSelector)& sel = g_app.context->MainSelector();
            if (!sel.IsNull()) {
                sel->Pick(x, y, g_app.view);
                if (sel->NbPicked() > 0) {
                    return sel->PickedPoint(1);
                }
            }
        } catch (...) {
        }
    }
    return g_app.modelCenter;
}

void OrbitCameraAroundPivot(int dx, int dy) {
    if (g_app.view.IsNull() || (dx == 0 && dy == 0)) return;
    const Handle(Graphic3d_Camera)& cam = g_app.view->Camera();
    if (cam.IsNull()) return;

    const double sens = 0.0075;
    const double yawAngle = -static_cast<double>(dx) * sens;
    const double pitchAngle = -static_cast<double>(dy) * sens;

    gp_Pnt eye = cam->Eye();
    gp_Pnt center = cam->Center();
    gp_Dir up = cam->OrthogonalizedUp();
    gp_Vec fwdVec(eye, center);
    if (fwdVec.SquareMagnitude() < 1e-12) return;
    gp_Dir fwd(fwdVec);

    gp_Vec rightVec = gp_Vec(fwd).Crossed(gp_Vec(up));
    if (rightVec.SquareMagnitude() < 1e-12) return;
    gp_Dir right(rightVec);

    gp_Trsf trYaw;
    trYaw.SetRotation(gp_Ax1(g_app.rotPivot, up), yawAngle);
    gp_Trsf trPitch;
    trPitch.SetRotation(gp_Ax1(g_app.rotPivot, right), pitchAngle);
    gp_Trsf tr = trPitch * trYaw;

    cam->SetEyeAndCenter(eye.Transformed(tr), center.Transformed(tr));
    cam->SetUp(up.Transformed(tr));
    cam->OrthogonalizeUp();
    g_app.view->Redraw();
}

void ResetAndFitView() {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll(2.0);
    g_app.view->Redraw();
    UpdateCompositeView();
}

void SetCreoView(CreoView orient) {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    ApplyCreoCameraOrientation(orient);
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll(2.0);
    g_app.view->Redraw();
    UpdateCompositeView();
}

void HandleViewMouseWheel(WPARAM wParam, int clientX, int clientY) {
    if (g_app.view.IsNull()) return;
    HideQuickBar();
    if (g_app.measureMode) {
        ClearMeasureHoverVisual(false);
    }
    if (g_app.hwndViewGL) {
        KillTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE);
    }

    // Coalesce any back-to-back queued WM_MOUSEWHEEL events over the 3D viewport
    // so rapid scrolling performs ONE crisp camera update + ONE fast frame instead of piling up!
    int totalDelta = GET_WHEEL_DELTA_WPARAM(wParam);
    if (g_app.hwndViewGL) {
        RECT viewRc;
        if (GetWindowRect(g_app.hwndViewGL, &viewRc)) {
            MSG nextMsg;
            while (PeekMessageW(&nextMsg, nullptr, WM_MOUSEWHEEL, WM_MOUSEWHEEL, PM_NOREMOVE)) {
                POINT pt = {GET_X_LPARAM(nextMsg.lParam), GET_Y_LPARAM(nextMsg.lParam)};
                if (!PtInRect(&viewRc, pt)) break;
                PeekMessageW(&nextMsg, nullptr, WM_MOUSEWHEEL, WM_MOUSEWHEEL, PM_REMOVE);
                totalDelta += GET_WHEEL_DELTA_WPARAM(nextMsg.wParam);
                ScreenToClient(g_app.hwndViewGL, &pt);
                clientX = pt.x;
                clientY = pt.y;
            }
        }
    }
    if (totalDelta == 0) return;

    const bool enteringLive = g_app.hasComposite;
    HideCompositeOverlay();

    // Fast interactive frame rate (0x MSAA while actively zooming; crisp AA restores once scrolling settles)
    auto& rParams = g_app.view->ChangeRenderingParams();
    if (rParams.NbMsaaSamples != 0) {
        rParams.NbMsaaSamples = 0;
    }

    int step = static_cast<int>(std::lround(static_cast<double>(totalDelta) * 20.0 / 120.0));
    if (step == 0) step = (totalDelta > 0) ? 4 : -4;
    step = std::clamp(step, -160, 160);

    // Match PTC Creo Parametric mouse wheel zoom direction
    g_app.view->StartZoomAtPoint(clientX, clientY);
    g_app.view->ZoomAtPoint(0, 0, 0, -step);
    if (enteringLive) {
        g_app.view->ZFitAll(2.0);
    }
    g_app.view->Redraw();
    ScheduleRecomposite(g_app.lineArtMode ? 320 : 200);
}

void StartNavInteraction(NavMode mode, int x, int y) {
    if (g_app.view.IsNull()) return;
    HideQuickBar();
    if (g_app.measureMode) {
        ClearMeasureHoverVisual(false);
    }
    KillTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE);
    HideCompositeOverlay();
    SetFocus(g_app.hwndViewGL);
    SetCapture(g_app.hwndViewGL);
    g_app.navMode = mode;
    g_app.lastX = x;
    g_app.lastY = y;

    // Fast 0x MSAA during live interactive orbit/pan/zoom (high-res AA restores on release)
    auto& rParams = g_app.view->ChangeRenderingParams();
    if (rParams.NbMsaaSamples != 0) {
        rParams.NbMsaaSamples = 0;
    }

    if (mode == NavMode::Rotate) {
        g_app.rotPivot = PickRotationPivot(x, y);
    } else if (mode == NavMode::Zoom) {
        g_app.view->StartZoomAtPoint(x, y);
    }
    g_app.view->Redraw();
}

void HandleMiddleDown(int x, int y) {
    bool shiftDown = (GetKeyState(VK_SHIFT) < 0);
    bool ctrlDown = (GetKeyState(VK_CONTROL) < 0);
    if (shiftDown) {
        StartNavInteraction(NavMode::Pan, x, y);
    } else if (ctrlDown) {
        StartNavInteraction(NavMode::Zoom, x, y);
    } else {
        StartNavInteraction(NavMode::Rotate, x, y);
    }
}

void FinishNavInteraction() {
    if (g_app.navMode == NavMode::None) return;
    g_app.navMode = NavMode::None;
    ReleaseCapture();
    if (!g_app.view.IsNull()) {
        g_app.view->ZFitAll(2.0);
    }
    UpdateCompositeView();
}

