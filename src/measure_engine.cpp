#include "app_internal.h"

// -----------------------------------------------------------------------------
// Creo-Style 3D Measurement Engine (Vertex / Edge / Face + Max Envelope LxWxH)
// -----------------------------------------------------------------------------


static void RepaintMeasureBarNow() {
    if (g_app.hwndMeasureBar && IsWindowVisible(g_app.hwndMeasureBar)) {
        InvalidateRect(g_app.hwndMeasureBar, nullptr, FALSE);
        UpdateWindow(g_app.hwndMeasureBar);
    }
}

static void RepaintMeasureCardNow() {
    if (g_app.hwndMeasureCard && IsWindowVisible(g_app.hwndMeasureCard)) {
        InvalidateRect(g_app.hwndMeasureCard, nullptr, FALSE);
        UpdateWindow(g_app.hwndMeasureCard);
    }
}

bool CopyTextToClipboard(HWND owner, const std::wstring& txt) {
    if (txt.empty()) return false;
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    const size_t bytes = (txt.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hMem) {
        CloseClipboard();
        return false;
    }
    void* dst = GlobalLock(hMem);
    if (dst) {
        memcpy(dst, txt.c_str(), bytes);
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
    } else {
        GlobalFree(hMem);
    }
    CloseClipboard();
    return true;
}

std::wstring FormatMm(double v, int prec) {
    std::wostringstream oss;
    oss << std::fixed << std::setprecision(prec) << v;
    return oss.str();
}

static std::string FormatMmAscii(double v, int prec = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(prec) << v;
    return oss.str();
}

static void RemoveAisVector(std::vector<Handle(AIS_InteractiveObject)>& objs) {
    if (!g_app.context.IsNull()) {
        for (auto& o : objs) {
            if (!o.IsNull()) {
                g_app.context->Remove(o, Standard_False);
            }
        }
    }
    objs.clear();
}

void ClearMeasureHoverVisual(bool redraw) {
    g_app.measureHoverShape.Nullify();
    if (!g_app.measureHoverAis.IsNull()) {
        if (!g_app.context.IsNull()) {
            g_app.context->Remove(g_app.measureHoverAis, Standard_False);
        }
        g_app.measureHoverAis.Nullify();
        if (redraw && !g_app.view.IsNull()) {
            g_app.view->Redraw();
        }
    }
}

static double GetMeasurePartDiag() {
    double d = std::sqrt(g_app.measureBBoxDX * g_app.measureBBoxDX +
                         g_app.measureBBoxDY * g_app.measureBBoxDY +
                         g_app.measureBBoxDZ * g_app.measureBBoxDZ);
    return (d > 1e-3) ? d : 100.0;
}

static Handle(AIS_TextLabel) CreateMeasureTextLabel(
    const gp_Pnt& pos,
    const std::string& text,
    const Quantity_Color& bgCol = Quantity_Color(0.11, 0.10, 0.09, Quantity_TOC_sRGB),
    double heightPx = 16.0)
{
    Handle(AIS_TextLabel) lbl = new AIS_TextLabel();
    lbl->SetText(TCollection_ExtendedString(text.c_str()));
    lbl->SetPosition(pos);
    lbl->SetFont("Microsoft JhengHei");
    lbl->SetFontAspect(Font_FA_Bold);
    const double scaledH = heightPx * std::clamp(static_cast<double>(g_app.dpiScale), 1.0, 1.5);
    lbl->SetHeight(scaledH);
    lbl->SetColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_sRGB));
    lbl->SetDisplayType(Aspect_TODT_SUBTITLE);
    lbl->SetColorSubTitle(bgCol);
    lbl->SetZLayer(Graphic3d_ZLayerId_Topmost);
    return lbl;
}

static Handle(AIS_Point) CreateMeasurePointMarker(
    const gp_Pnt& p,
    const Quantity_Color& col,
    bool isHover = false)
{
    // Constant screen-space hollow ring + center dot (like Creo snap marker): stays crisp & tiny at any zoom!
    Handle(Geom_CartesianPoint) gpPt = new Geom_CartesianPoint(p);
    Handle(AIS_Point) ais = new AIS_Point(gpPt);
    const float markerScale = isHover ? 1.15f : 1.45f;
    ais->Attributes()->SetPointAspect(new Prs3d_PointAspect(Aspect_TOM_O_POINT, col, markerScale));
    ais->SetZLayer(Graphic3d_ZLayerId_Topmost);
    return ais;
}

static Handle(AIS_Shape) CreateMeasureLineSegment(
    const gp_Pnt& p1,
    const gp_Pnt& p2,
    const Quantity_Color& col,
    float widthPx,
    Aspect_TypeOfLine lineStyle = Aspect_TOL_SOLID,
    bool topmost = true)
{
    if (p1.Distance(p2) < 1e-5) return Handle(AIS_Shape)();
    TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(p1, p2).Edge();
    Handle(AIS_Shape) ais = new AIS_Shape(edge);
    Handle(Prs3d_Drawer) d = ais->Attributes();
    d->SetWireAspect(new Prs3d_LineAspect(col, lineStyle, widthPx));
    d->SetFreeBoundaryAspect(new Prs3d_LineAspect(col, lineStyle, widthPx));
    d->SetUnFreeBoundaryAspect(new Prs3d_LineAspect(col, lineStyle, widthPx));
    if (topmost) {
        ais->SetZLayer(Graphic3d_ZLayerId_Topmost);
    }
    return ais;
}

static int GetMeasureDisplayMode(const TopoDS_Shape& s) {
    if (s.IsNull()) return 0;
    if (s.ShapeType() == TopAbs_VERTEX) return 0;
    if (s.ShapeType() == TopAbs_EDGE) return AIS_WireFrame;
    return AIS_Shaded;
}

static Handle(AIS_InteractiveObject) CreateMeasureEntityHighlight(const TopoDS_Shape& s, bool isHover) {
    if (s.IsNull()) return Handle(AIS_InteractiveObject)();
    const Quantity_Color col = isHover
                                   ? Quantity_Color(1.0, 0.68, 0.18, Quantity_TOC_sRGB)  // Warm amber hover
                                   : Quantity_Color(0.95, 0.36, 0.10, Quantity_TOC_sRGB); // Vivid brand orange picked
    if (s.ShapeType() == TopAbs_VERTEX) {
        gp_Pnt pt = BRep_Tool::Pnt(TopoDS::Vertex(s));
        return CreateMeasurePointMarker(pt, col, isHover);
    }
    if (s.ShapeType() == TopAbs_EDGE) {
        Handle(AIS_Shape) ais = new AIS_Shape(s);
        Handle(Prs3d_Drawer) d = ais->Attributes();
        const float w = isHover ? 3.0f : 4.0f;
        d->SetWireAspect(new Prs3d_LineAspect(col, Aspect_TOL_SOLID, w));
        d->SetFreeBoundaryAspect(new Prs3d_LineAspect(col, Aspect_TOL_SOLID, w));
        d->SetUnFreeBoundaryAspect(new Prs3d_LineAspect(col, Aspect_TOL_SOLID, w));
        ais->SetZLayer(Graphic3d_ZLayerId_Topmost);
        return ais;
    }
    if (s.ShapeType() == TopAbs_FACE) {
        Handle(AIS_Shape) ais = new AIS_Shape(s);
        Handle(Prs3d_Drawer) d = ais->Attributes();
        d->SetAutoTriangulation(Standard_False);
        d->SetFaceBoundaryDraw(Standard_False);
        d->SetupOwnShadingAspect();
        if (!d->ShadingAspect().IsNull() && !d->ShadingAspect()->Aspect().IsNull()) {
            auto asp = d->ShadingAspect()->Aspect();
            asp->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);
            asp->SetFaceCulling(Graphic3d_TypeOfBackfacingModel_DoubleSided);
            asp->SetPolygonOffsets(Aspect_POM_Fill, -1.8f, -3.5f);
            asp->SetDistinguishOff();
            asp->SetInteriorColor(col);
            asp->SetBackInteriorColor(col);
            Graphic3d_MaterialAspect mat(Graphic3d_NameOfMaterial_Plastered);
            mat.SetMaterialType(Graphic3d_MATERIAL_ASPECT);
            mat.SetAmbientColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
            mat.SetDiffuseColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
            mat.SetTransparency(isHover ? 0.68f : 0.50f);
            asp->SetFrontMaterial(mat);
            asp->SetBackMaterial(mat);
        }
        return ais;
    }
    return Handle(AIS_InteractiveObject)();
}

void RebuildMeasureBBoxVisual() {
    RemoveAisVector(g_app.measureBBoxAis);
    g_app.measureHasBBox = false;
    g_app.measureBBoxDX = g_app.measureBBoxDY = g_app.measureBBoxDZ = 0.0;
    if (!g_app.measureMode || g_app.context.IsNull() ||
        (!g_app.measureWholeAsm && g_app.measureTargetParts.empty())) {
        return;
    }

    SafeInvoke([&]() {
        Bnd_Box bb;
        int cnt = 0;
        const int nParts = static_cast<int>(g_app.parts.size());
        if (g_app.measureWholeAsm) {
            for (int i = 0; i < nParts; ++i) {
                const auto& p = g_app.parts[static_cast<size_t>(i)];
                if (p.visible && !p.shape.IsNull()) {
                    BRepBndLib::Add(p.shape, bb, Standard_True);
                    ++cnt;
                }
            }
            if (cnt == 0 || bb.IsVoid()) return;
        } else {
            BRep_Builder b;
            TopoDS_Compound comp;
            b.MakeCompound(comp);
            for (int idx : g_app.measureTargetParts) {
                if (idx >= 0 && idx < nParts && !g_app.parts[static_cast<size_t>(idx)].shape.IsNull()) {
                    b.Add(comp, g_app.parts[static_cast<size_t>(idx)].shape);
                    ++cnt;
                }
            }
            if (cnt == 0) return;

            BRepBndLib::AddOptimal(comp, bb, Standard_True, Standard_False);
            if (bb.IsVoid()) {
                BRepBndLib::Add(comp, bb);
            }
            if (bb.IsVoid()) return;
        }

        double x1, y1, z1, x2, y2, z2;
        bb.Get(x1, y1, z1, x2, y2, z2);
        g_app.measureHasBBox = true;
        g_app.measureBBoxDX = std::max(0.0, x2 - x1);
        g_app.measureBBoxDY = std::max(0.0, y2 - y1);
        g_app.measureBBoxDZ = std::max(0.0, z2 - z1);

        if (!g_app.measureShowBBox) return;

        const gp_Pnt c[8] = {
            gp_Pnt(x1, y1, z1), gp_Pnt(x2, y1, z1), gp_Pnt(x2, y2, z1), gp_Pnt(x1, y2, z1),
            gp_Pnt(x1, y1, z2), gp_Pnt(x2, y1, z2), gp_Pnt(x2, y2, z2), gp_Pnt(x1, y2, z2)
        };
        const int wirePairs[9][2] = {
            {0, 1}, {1, 2}, {2, 3}, {3, 0},
            {5, 6}, {6, 7},
            {0, 4}, {2, 6}, {3, 7}
        };
        // Dashed warm-orange cage for the 9 secondary edges
        BRep_Builder wb;
        TopoDS_Compound cage;
        wb.MakeCompound(cage);
        for (const auto& ep : wirePairs) {
            if (c[ep[0]].Distance(c[ep[1]]) > 1e-5) {
                wb.Add(cage, BRepBuilderAPI_MakeEdge(c[ep[0]], c[ep[1]]).Edge());
            }
        }
        Handle(AIS_Shape) cageAis = new AIS_Shape(cage);
        Quantity_Color cageCol(0.95, 0.42, 0.14, Quantity_TOC_sRGB);
        cageAis->Attributes()->SetWireAspect(new Prs3d_LineAspect(cageCol, Aspect_TOL_DASH, 1.5f));
        cageAis->Attributes()->SetFreeBoundaryAspect(new Prs3d_LineAspect(cageCol, Aspect_TOL_DASH, 1.5f));
        g_app.context->Display(cageAis, AIS_WireFrame, -1, Standard_False);
        g_app.measureBBoxAis.push_back(cageAis);

        // Highlight the 3 primary X / Y / Z outer dimension edges & place crisp Microsoft JhengHei mm labels!
        const Quantity_Color colX(0.95, 0.32, 0.14, Quantity_TOC_sRGB);
        const Quantity_Color colY(0.16, 0.68, 0.42, Quantity_TOC_sRGB);
        const Quantity_Color colZ(0.20, 0.54, 0.92, Quantity_TOC_sRGB);

        // X edge: front-bottom (4 -> 5), Y edge: front-left (4 -> 7), Z edge: right-bottom (1 -> 5)
        auto addAxisEdgeAndLabel = [&](const gp_Pnt& a, const gp_Pnt& bPt,
                                       const Quantity_Color& col, const std::string& tag, double val) {
            if (a.Distance(bPt) <= 1e-5) return;
            Handle(AIS_Shape) seg = CreateMeasureLineSegment(a, bPt, col, 2.5f, Aspect_TOL_SOLID, false);
            if (!seg.IsNull()) {
                g_app.context->Display(seg, AIS_WireFrame, -1, Standard_False);
                g_app.measureBBoxAis.push_back(seg);
            }
            gp_Pnt mid((a.X() + bPt.X()) * 0.5, (a.Y() + bPt.Y()) * 0.5, (a.Z() + bPt.Z()) * 0.5);
            Handle(AIS_TextLabel) lbl = CreateMeasureTextLabel(mid, tag + " " + FormatMmAscii(val) + " mm", col, 16.0);
            g_app.context->Display(lbl, 0, -1, Standard_False);
            g_app.measureBBoxAis.push_back(lbl);
        };

        addAxisEdgeAndLabel(c[4], c[5], colX, "X", g_app.measureBBoxDX);
        addAxisEdgeAndLabel(c[4], c[7], colY, "Y", g_app.measureBBoxDY);
        addAxisEdgeAndLabel(c[1], c[5], colZ, "Z", g_app.measureBBoxDZ);
    });
}

static void SetMeasureDefaultPrompt() {
    g_app.measureCopyText.clear();
    switch (g_app.measureTool) {
        case MeasureTool::Distance:
            if (g_app.measurePick1.IsNull()) {
                g_app.measureResultPrimary = L"請點選第 1 個「點 / 線 / 面」";
                g_app.measureResultDetail = L"選取第 1 項後，按住 Ctrl 再點第 2 項即可量測距離 (mm)";
            } else {
                g_app.measureResultPrimary = L"已選第 1 項｜請按住 Ctrl 點選第 2 個位置";
                g_app.measureResultDetail = L"未按 Ctrl 直接點擊將重新指定第 1 個位置（與 Creo 一致）";
            }
            break;
        case MeasureTool::Radius:
            g_app.measureResultPrimary = L"請點選圓弧邊線、圓孔或圓角曲面";
            g_app.measureResultDetail = L"自動計算半徑 R 與直徑 Ø (mm)";
            break;
        case MeasureTool::Length:
            g_app.measureResultPrimary = L"請點選模型上的任意邊線 (直線 / 弧線 / 曲線)";
            g_app.measureResultDetail = L"計算實際 3D 曲線長度 (mm)";
            break;
        case MeasureTool::Angle:
            if (g_app.measurePick1.IsNull()) {
                g_app.measureResultPrimary = L"請點選第 1 個「平面 / 圓柱面 / 直線邊」";
                g_app.measureResultDetail = L"選取第 1 項後，按住 Ctrl 再點第 2 項（兩面不須相鄰）";
            } else {
                g_app.measureResultPrimary = L"已選第 1 項｜請按住 Ctrl 點選第 2 個平面或邊線";
                g_app.measureResultDetail = L"任兩平面皆可量測夾角（不須相鄰），未按 Ctrl 將重選第 1 項";
            }
            break;
    }
    if (g_app.measureShowBBox && g_app.measureHasBBox && g_app.measureCopyText.empty()) {
        std::wostringstream cp;
        cp << L"X " << FormatMm(g_app.measureBBoxDX)
           << L" x Y " << FormatMm(g_app.measureBBoxDY)
           << L" x Z " << FormatMm(g_app.measureBBoxDZ) << L" mm";
        g_app.measureCopyText = cp.str();
    }
}

void ClearMeasureEntities(bool redraw) {
    g_app.measurePick1.Nullify();
    g_app.measurePick2.Nullify();
    ClearMeasureHoverVisual(false);
    RemoveAisVector(g_app.measurePickAis);
    RemoveAisVector(g_app.measureAnnotAis);
    SetMeasureDefaultPrompt();
    if (redraw && !g_app.view.IsNull()) {
        g_app.view->Redraw();
    }
    RepaintMeasureBarNow();
    RepaintMeasureCardNow();
}

bool IsMeasureTargetPart(int partIdx) {
    if (partIdx < 0 || partIdx >= static_cast<int>(g_app.parts.size())) return false;
    if (g_app.measureWholeAsm) {
        return g_app.parts[static_cast<size_t>(partIdx)].visible;
    }
    return std::find(g_app.measureTargetParts.begin(), g_app.measureTargetParts.end(), partIdx) !=
           g_app.measureTargetParts.end();
}

static void ActivateMeasureSubModesForPart(const Handle(AIS_ColoredShape)& ais) {
    if (g_app.context.IsNull() || ais.IsNull()) return;
    switch (g_app.measureTool) {
        case MeasureTool::Distance:
            g_app.context->Activate(ais, AIS_Shape::SelectionMode(TopAbs_VERTEX), Standard_False);
            g_app.context->Activate(ais, AIS_Shape::SelectionMode(TopAbs_EDGE), Standard_False);
            g_app.context->Activate(ais, AIS_Shape::SelectionMode(TopAbs_FACE), Standard_False);
            break;
        case MeasureTool::Radius:
            g_app.context->Activate(ais, AIS_Shape::SelectionMode(TopAbs_EDGE), Standard_False);
            g_app.context->Activate(ais, AIS_Shape::SelectionMode(TopAbs_FACE), Standard_False);
            break;
        case MeasureTool::Length:
            g_app.context->Activate(ais, AIS_Shape::SelectionMode(TopAbs_EDGE), Standard_False);
            break;
        case MeasureTool::Angle:
            g_app.context->Activate(ais, AIS_Shape::SelectionMode(TopAbs_FACE), Standard_False);
            g_app.context->Activate(ais, AIS_Shape::SelectionMode(TopAbs_EDGE), Standard_False);
            break;
    }
}

void ActivateMeasureSelectionModes() {
    if (g_app.context.IsNull()) return;
    const int nParts = static_cast<int>(g_app.parts.size());
    SafeInvoke([&]() {
        g_app.measureLazySubParts.clear();
        if (g_app.measureWholeAsm) {
            // Whole-Assembly Measure Mode: keep lightweight Mode 0 (TopAbs_SHAPE) active on all visible
            // parts for instant entry even on 1000+ part assemblies; sub-shape modes activate lazily on hover/click!
            for (int i = 0; i < nParts; ++i) {
                auto& p = g_app.parts[static_cast<size_t>(i)];
                if (p.aisShape.IsNull()) continue;
                g_app.context->Deactivate(p.aisShape);
                if (p.displayed && p.visible) {
                    g_app.context->Activate(p.aisShape, 0, Standard_False);
                }
            }
            return;
        }
        for (int i = 0; i < nParts; ++i) {
            auto& p = g_app.parts[static_cast<size_t>(i)];
            if (p.aisShape.IsNull()) continue;
            // Always deactivate non-target ghost context parts so mouse clicks pass cleanly to the target part!
            g_app.context->Deactivate(p.aisShape);
            if (!IsMeasureTargetPart(i)) continue;
            ActivateMeasureSubModesForPart(p.aisShape);
        }
    });
}

static bool PickMeasureSubShape(int x, int y, TopoDS_Shape& outShape) {
    outShape.Nullify();
    if (!g_app.measureMode || g_app.context.IsNull() || g_app.view.IsNull() ||
        (!g_app.measureWholeAsm && g_app.measureTargetParts.empty())) {
        return false;
    }

    bool found = false;
    SafeInvoke([&]() {
        const Handle(StdSelect_ViewerSelector3d)& sel = g_app.context->MainSelector();
        if (sel.IsNull()) return;
        sel->SetPixelTolerance(6);
        sel->Pick(x, y, g_app.view);
        Standard_Integer nb = sel->NbPicked();
        if (nb <= 0) return;

        // Whole-Assembly 2-stage lazy sub-shape activation:
        // Activate VERTEX/EDGE/FACE modes ONLY on the 1..3 frontmost parts under the cursor (LRU cache <= 12)
        if (g_app.measureWholeAsm) {
            std::vector<int> hitParts;
            hitParts.reserve(3);
            const int nParts = static_cast<int>(g_app.parts.size());
            for (Standard_Integer k = 1; k <= nb && hitParts.size() < 3; ++k) {
                Handle(SelectMgr_EntityOwner) own = sel->Picked(k);
                if (own.IsNull() || !own->HasSelectable()) continue;
                auto it = g_app.aisToPartIdx.find(own->Selectable().get());
                if (it == g_app.aisToPartIdx.end()) continue;
                const int pid = it->second;
                if (pid < 0 || pid >= nParts || !g_app.parts[static_cast<size_t>(pid)].visible) continue;
                if (std::find(hitParts.begin(), hitParts.end(), pid) == hitParts.end()) {
                    hitParts.push_back(pid);
                }
            }
            if (hitParts.empty()) return;

            bool activatedAny = false;
            for (int pid : hitParts) {
                if (std::find(g_app.measureLazySubParts.begin(), g_app.measureLazySubParts.end(), pid) ==
                    g_app.measureLazySubParts.end()) {
                    // Keep active sub-shape BVH cache compact (<= 12 recently touched parts)
                    while (g_app.measureLazySubParts.size() >= 12) {
                        const int oldPid = g_app.measureLazySubParts.front();
                        g_app.measureLazySubParts.erase(g_app.measureLazySubParts.begin());
                        if (oldPid >= 0 && oldPid < nParts) {
                            auto& op = g_app.parts[static_cast<size_t>(oldPid)];
                            if (!op.aisShape.IsNull()) {
                                g_app.context->Deactivate(op.aisShape);
                                if (op.displayed && op.visible) {
                                    g_app.context->Activate(op.aisShape, 0, Standard_False);
                                }
                            }
                        }
                    }
                    auto& hp = g_app.parts[static_cast<size_t>(pid)];
                    if (!hp.aisShape.IsNull() && hp.displayed) {
                        ActivateMeasureSubModesForPart(hp.aisShape);
                        g_app.measureLazySubParts.push_back(pid);
                        activatedAny = true;
                    }
                }
            }
            if (activatedAny) {
                sel->Pick(x, y, g_app.view);
                nb = sel->NbPicked();
                if (nb <= 0) return;
            }
        }

        // Gather frontmost valid sub-shape depth on target part(s) so we NEVER snap to hidden back vertices!
        double frontDepth = 1e30;
        for (Standard_Integer k = 1; k <= nb; ++k) {
            Handle(StdSelect_BRepOwner) own = Handle(StdSelect_BRepOwner)::DownCast(sel->Picked(k));
            if (own.IsNull() || !own->HasSelectable() || !own->HasShape()) continue;
            const TopAbs_ShapeEnum st = own->Shape().ShapeType();
            if (st != TopAbs_VERTEX && st != TopAbs_EDGE && st != TopAbs_FACE) continue;
            auto it = g_app.aisToPartIdx.find(own->Selectable().get());
            if (it == g_app.aisToPartIdx.end() || !IsMeasureTargetPart(it->second)) continue;
            double d = sel->PickedData(k).Depth;
            if (d < frontDepth) frontDepth = d;
        }
        if (frontDepth > 1e29) return;

        const double depthTol = std::max(0.8, GetMeasurePartDiag() * 0.015);
        TopoDS_Shape bestV, bestE, bestF;

        for (Standard_Integer k = 1; k <= nb; ++k) {
            Handle(StdSelect_BRepOwner) own = Handle(StdSelect_BRepOwner)::DownCast(sel->Picked(k));
            if (own.IsNull() || !own->HasSelectable() || !own->HasShape()) continue;
            const TopAbs_ShapeEnum st = own->Shape().ShapeType();
            if (st != TopAbs_VERTEX && st != TopAbs_EDGE && st != TopAbs_FACE) continue;
            auto it = g_app.aisToPartIdx.find(own->Selectable().get());
            if (it == g_app.aisToPartIdx.end() || !IsMeasureTargetPart(it->second)) continue;
            double d = sel->PickedData(k).Depth;
            if (d > frontDepth + depthTol) continue;

            const TopoDS_Shape& s = own->Shape();
            if (s.IsNull()) continue;
            if (st == TopAbs_VERTEX && bestV.IsNull()) bestV = s;
            else if (st == TopAbs_EDGE && bestE.IsNull()) bestE = s;
            else if (st == TopAbs_FACE && bestF.IsNull()) bestF = s;
        }

        // Creo-style smart entity priority per active tool
        switch (g_app.measureTool) {
            case MeasureTool::Distance:
                if (!bestV.IsNull()) outShape = bestV;
                else if (!bestE.IsNull()) outShape = bestE;
                else if (!bestF.IsNull()) outShape = bestF;
                break;
            case MeasureTool::Radius: {
                bool edgeIsStraight = false;
                if (!bestE.IsNull()) {
                    try {
                        BRepAdaptor_Curve ec(TopoDS::Edge(bestE));
                        edgeIsStraight = (ec.GetType() == GeomAbs_Line);
                    } catch (...) {}
                }
                if (!bestE.IsNull() && (!edgeIsStraight || bestF.IsNull())) outShape = bestE;
                else if (!bestF.IsNull()) outShape = bestF;
                break;
            }
            case MeasureTool::Length:
                if (!bestE.IsNull()) outShape = bestE;
                break;
            case MeasureTool::Angle:
                if (!bestF.IsNull()) outShape = bestF;
                else if (!bestE.IsNull()) outShape = bestE;
                break;
        }
        found = !outShape.IsNull();
    });
    return found;
}

static bool TryGetShapeCenter(const TopoDS_Shape& s, gp_Pnt& outCenter) {
    if (s.IsNull()) return false;
    if (s.ShapeType() == TopAbs_EDGE) {
        BRepAdaptor_Curve c(TopoDS::Edge(s));
        if (c.GetType() == GeomAbs_Circle) {
            outCenter = c.Circle().Location();
            return true;
        }
    } else if (s.ShapeType() == TopAbs_FACE) {
        BRepAdaptor_Surface sf(TopoDS::Face(s));
        if (sf.GetType() == GeomAbs_Cylinder) {
            outCenter = sf.Cylinder().Location();
            return true;
        }
        if (sf.GetType() == GeomAbs_Sphere) {
            outCenter = sf.Sphere().Location();
            return true;
        }
    }
    return false;
}

static bool TryExtractDirectionAndAnchor(
    const TopoDS_Shape& s,
    gp_Dir& outDir,
    gp_Pnt& outAnchor,
    bool& outIsPlaneNormal)
{
    outIsPlaneNormal = false;
    if (s.IsNull()) return false;

    if (s.ShapeType() == TopAbs_FACE) {
        const TopoDS_Face f = TopoDS::Face(s);
        BRepAdaptor_Surface sf(f);
        const double u1 = sf.FirstUParameter(), u2 = sf.LastUParameter();
        const double v1 = sf.FirstVParameter(), v2 = sf.LastVParameter();
        const double uMid = (u1 + u2) * 0.5;
        const double vMid = (v1 + v2) * 0.5;
        outAnchor = sf.Value(uMid, vMid);

        // Use actual trimmed face center of mass for clean 3D label anchoring (works on U-shaped/cutout faces!)
        GProp_GProps sp;
        BRepGProp::SurfaceProperties(f, sp);
        if (sp.Mass() > 1e-6) {
            outAnchor = sp.CentreOfMass();
        }

        const GeomAbs_SurfaceType st = sf.GetType();
        if (st == GeomAbs_Plane) {
            outDir = sf.Plane().Axis().Direction();
            outIsPlaneNormal = true;
            return true;
        }
        if (st == GeomAbs_Cylinder) {
            outDir = sf.Cylinder().Axis().Direction();
            outIsPlaneNormal = false;
            return true;
        }
        if (st == GeomAbs_Cone) {
            outDir = sf.Cone().Axis().Direction();
            outIsPlaneNormal = false;
            return true;
        }

        // Creo / CAD STEP exports frequently convert drafted, offset, or extruded flat faces into
        // B-Spline / Extrusion / Offset surfaces. Recognize planar faces robustly using BRepLib_FindSurface!
        BRepLib_FindSurface finder(f, 0.05, Standard_True);
        if (finder.Found()) {
            Handle(Geom_Plane) pln = Handle(Geom_Plane)::DownCast(finder.Surface());
            if (!pln.IsNull()) {
                outDir = pln->Pln().Axis().Direction();
                outIsPlaneNormal = true;
                return true;
            }
        }

        // Secondary fallback: sample a 5x5 grid of surface normals inside the trimmed UV range.
        // If all valid normals agree within ~2 deg, the face is effectively planar (e.g. slightly tolerant STEP B-Spline).
        if (std::isfinite(u1) && std::isfinite(u2) && std::isfinite(v1) && std::isfinite(v2) &&
            (u2 - u1) > 1e-9 && (v2 - v1) > 1e-9) {
            gp_Vec sumN(0.0, 0.0, 0.0);
            gp_Vec refN(0.0, 0.0, 0.0);
            bool hasRef = false;
            double minDot = 1.0;
            int validCnt = 0;

            for (int iu = 0; iu < 5; ++iu) {
                const double u = u1 + (u2 - u1) * (0.15 + 0.70 * (static_cast<double>(iu) / 4.0));
                for (int iv = 0; iv < 5; ++iv) {
                    const double v = v1 + (v2 - v1) * (0.15 + 0.70 * (static_cast<double>(iv) / 4.0));
                    gp_Pnt p;
                    gp_Vec dU, dV;
                    sf.D1(u, v, p, dU, dV);
                    gp_Vec n = dU.Crossed(dV);
                    const double mag = n.Magnitude();
                    if (mag < 1e-9) continue;
                    n.Divide(mag);
                    if (!hasRef) {
                        refN = n;
                        hasRef = true;
                    } else {
                        double dt = n.Dot(refN);
                        if (dt < 0.0) {
                            n.Reverse();
                            dt = -dt;
                        }
                        if (dt < minDot) minDot = dt;
                    }
                    sumN.Add(n);
                    ++validCnt;
                }
            }
            if (validCnt >= 3 && minDot >= 0.99939 && sumN.Magnitude() > 1e-6) {
                outDir = gp_Dir(sumN);
                outIsPlaneNormal = true;
                return true;
            }
        }
    } else if (s.ShapeType() == TopAbs_EDGE) {
        BRepAdaptor_Curve c(TopoDS::Edge(s));
        const double u0 = c.FirstParameter(), u1 = c.LastParameter();
        outAnchor = c.Value((u0 + u1) * 0.5);
        outIsPlaneNormal = false;
        if (c.GetType() == GeomAbs_Line) {
            outDir = c.Line().Direction();
            return true;
        }
        const gp_Pnt p0 = c.Value(u0), p1 = c.Value(u1);
        const double chord = p0.Distance(p1);
        if (chord > 1e-5) {
            outDir = gp_Dir(gp_Vec(p0, p1));
            return true;
        }
    }
    return false;
}

static void ExecuteActiveMeasurement() {
    RemoveAisVector(g_app.measureAnnotAis);
    if (g_app.context.IsNull() || g_app.measurePick1.IsNull()) return;

    const Quantity_Color dimCol(0.95, 0.36, 0.10, Quantity_TOC_sRGB);
    const Quantity_Color pillBg(0.11, 0.10, 0.09, Quantity_TOC_sRGB);

    SafeInvoke([&]() {
        if (g_app.measureTool == MeasureTool::Distance && !g_app.measurePick2.IsNull()) {
            BRepExtrema_DistShapeShape distTool(g_app.measurePick1, g_app.measurePick2);
            distTool.Perform();
            if (distTool.IsDone() && distTool.NbSolution() > 0) {
                const double dist = distTool.Value();
                const gp_Pnt p1 = distTool.PointOnShape1(1);
                const gp_Pnt p2 = distTool.PointOnShape2(1);
                const double dx = std::fabs(p2.X() - p1.X());
                const double dy = std::fabs(p2.Y() - p1.Y());
                const double dz = std::fabs(p2.Z() - p1.Z());

                auto sp1 = CreateMeasurePointMarker(p1, dimCol, false);
                auto sp2 = CreateMeasurePointMarker(p2, dimCol, false);
                g_app.context->Display(sp1, 0, -1, Standard_False);
                g_app.context->Display(sp2, 0, -1, Standard_False);
                g_app.measureAnnotAis.push_back(sp1);
                g_app.measureAnnotAis.push_back(sp2);

                if (dist > 1e-4) {
                    auto lineAis = CreateMeasureLineSegment(p1, p2, dimCol, 2.8f, Aspect_TOL_SOLID, true);
                    if (!lineAis.IsNull()) {
                        g_app.context->Display(lineAis, AIS_WireFrame, -1, Standard_False);
                        g_app.measureAnnotAis.push_back(lineAis);
                    }
                }
                gp_Pnt mid((p1.X() + p2.X()) * 0.5, (p1.Y() + p2.Y()) * 0.5, (p1.Z() + p2.Z()) * 0.5);
                auto lbl = CreateMeasureTextLabel(mid, "D = " + FormatMmAscii(dist) + " mm", pillBg, 16.0);
                g_app.context->Display(lbl, 0, -1, Standard_False);
                g_app.measureAnnotAis.push_back(lbl);

                g_app.measureResultPrimary = L"距離 D = " + FormatMm(dist) + L" mm";
                std::wostringstream det;
                det << L"ΔX " << FormatMm(dx) << L"  |  ΔY " << FormatMm(dy) << L"  |  ΔZ " << FormatMm(dz) << L" mm";
                gp_Pnt c1, c2;
                if (TryGetShapeCenter(g_app.measurePick1, c1) && TryGetShapeCenter(g_app.measurePick2, c2)) {
                    double cDist = c1.Distance(c2);
                    if (cDist > 1e-3 && std::fabs(cDist - dist) > 1e-2) {
                        det << L"  |  中心距 " << FormatMm(cDist) << L" mm";
                    }
                }
                g_app.measureResultDetail = det.str();
                g_app.measureCopyText = FormatMm(dist) + L" mm";
            } else {
                g_app.measureResultPrimary = L"無法計算距離";
                g_app.measureResultDetail = L"請重新點選其他點、邊線或曲面";
            }
        } else if (g_app.measureTool == MeasureTool::Radius) {
            bool measured = false;
            const double maxVisRad = std::max(50.0, GetMeasurePartDiag() * 1.5);

            auto showRadiusOverlay = [&](const gp_Pnt& surfPt,
                                         bool hasCenter,
                                         const gp_Pnt& centerPt,
                                         const std::string& labelText,
                                         double radVal) {
                const bool drawVec = hasCenter && radVal > 1e-4 && radVal <= maxVisRad &&
                                     surfPt.Distance(centerPt) > 1e-4;
                if (drawVec) {
                    auto spC = CreateMeasurePointMarker(centerPt, dimCol, false);
                    auto radLine = CreateMeasureLineSegment(centerPt, surfPt, dimCol, 2.5f, Aspect_TOL_SOLID, true);
                    g_app.context->Display(spC, 0, -1, Standard_False);
                    g_app.measureAnnotAis.push_back(spC);
                    if (!radLine.IsNull()) {
                        g_app.context->Display(radLine, AIS_WireFrame, -1, Standard_False);
                        g_app.measureAnnotAis.push_back(radLine);
                    }
                }
                const gp_Pnt lblPos = drawVec
                                          ? gp_Pnt((centerPt.X() + surfPt.X()) * 0.5,
                                                   (centerPt.Y() + surfPt.Y()) * 0.5,
                                                   (centerPt.Z() + surfPt.Z()) * 0.5)
                                          : surfPt;
                auto lbl = CreateMeasureTextLabel(lblPos, labelText, pillBg, 16.0);
                g_app.context->Display(lbl, 0, -1, Standard_False);
                g_app.measureAnnotAis.push_back(lbl);
            };

            if (g_app.measurePick1.ShapeType() == TopAbs_EDGE) {
                BRepAdaptor_Curve c(TopoDS::Edge(g_app.measurePick1));
                const double u0 = c.FirstParameter(), u1 = c.LastParameter();
                const gp_Pnt mid = c.Value((u0 + u1) * 0.5);
                if (c.GetType() == GeomAbs_Circle) {
                    const double R = c.Circle().Radius();
                    const gp_Pnt cen = c.Circle().Location();
                    showRadiusOverlay(mid, true, cen,
                                      "R " + FormatMmAscii(R) + " / D " + FormatMmAscii(R * 2.0) + " mm", R);
                    g_app.measureResultPrimary = L"圓弧邊線｜半徑 R = " + FormatMm(R) + L" mm  |  直徑 Ø = " + FormatMm(R * 2.0) + L" mm";
                    g_app.measureResultDetail = L"圓心 (" + FormatMm(cen.X(), 1) + L", " + FormatMm(cen.Y(), 1) + L", " + FormatMm(cen.Z(), 1) + L")";
                    g_app.measureCopyText = L"R" + FormatMm(R) + L" mm (Ø" + FormatMm(R * 2.0) + L" mm)";
                    measured = true;
                } else if (c.GetType() == GeomAbs_Line) {
                    g_app.measureResultPrimary = L"此邊線為直線｜無半徑 (R = ∞)";
                    g_app.measureResultDetail = L"請點選圓弧邊、圓柱孔或圓角 (R角) 曲面（欲量長度請切換「長度」工具）";
                    g_app.measureCopyText.clear();
                    measured = true;
                } else {
                    // Exact differential curvature sampling via BRepLProp_CLProps for NURBS/BSpline fillet edges
                    std::vector<double> rSamples;
                    rSamples.reserve(7);
                    int validCurvPts = 0;
                    bool hasMidCen = false;
                    gp_Pnt midCen = mid;
                    try {
                        BRepLProp_CLProps clp(c, 2, 1e-7);
                        for (int k = 0; k < 7; ++k) {
                            const double u = u0 + (u1 - u0) * (0.08 + 0.84 * (static_cast<double>(k) / 6.0));
                            clp.SetParameter(u);
                            const double kappa = clp.Curvature();
                            if (std::isfinite(kappa)) {
                                ++validCurvPts;
                                if (kappa > 1e-4 && kappa < 1e4) {
                                    rSamples.push_back(1.0 / kappa);
                                    if (k == 3) {
                                        gp_Pnt cc;
                                        clp.CentreOfCurvature(cc);
                                        if (std::isfinite(cc.X()) && std::isfinite(cc.Y()) && std::isfinite(cc.Z())) {
                                            midCen = cc;
                                            hasMidCen = true;
                                        }
                                    }
                                }
                            }
                        }
                    } catch (...) {}

                    if (rSamples.size() >= 3) {
                        std::sort(rSamples.begin(), rSamples.end());
                        const double rLo = rSamples.front();
                        const double rMed = rSamples[rSamples.size() / 2];
                        const double rHi = rSamples.back();
                        const bool isConstR = (rHi - rLo) <= std::max(0.03, rMed * 0.025);
                        if (isConstR) {
                            showRadiusOverlay(mid, hasMidCen, midCen,
                                              "R " + FormatMmAscii(rMed) + " / D " + FormatMmAscii(rMed * 2.0) + " mm", rMed);
                            g_app.measureResultPrimary = L"圓弧邊線｜半徑 R = " + FormatMm(rMed) + L" mm  |  直徑 Ø = " + FormatMm(rMed * 2.0) + L" mm";
                            g_app.measureResultDetail = hasMidCen
                                                            ? (L"曲率中心 (" + FormatMm(midCen.X(), 1) + L", " + FormatMm(midCen.Y(), 1) + L", " + FormatMm(midCen.Z(), 1) + L")")
                                                            : L"等半徑圓弧曲線";
                            g_app.measureCopyText = L"R" + FormatMm(rMed) + L" mm (Ø" + FormatMm(rMed * 2.0) + L" mm)";
                        } else {
                            showRadiusOverlay(mid, false, mid,
                                              "R " + FormatMmAscii(rLo) + " ~ " + FormatMmAscii(rHi) + " mm", rMed);
                            g_app.measureResultPrimary = L"變半徑邊線｜半徑 R = " + FormatMm(rLo) + L" ~ " + FormatMm(rHi) + L" mm";
                            g_app.measureResultDetail = L"中位數半徑 R ≈ " + FormatMm(rMed) + L" mm  |  近似直徑 Ø ≈ " + FormatMm(rMed * 2.0) + L" mm";
                            g_app.measureCopyText = L"R" + FormatMm(rMed) + L" mm (R" + FormatMm(rLo) + L"~" + FormatMm(rHi) + L" mm)";
                        }
                        measured = true;
                    } else if (validCurvPts > 0 && rSamples.empty()) {
                        g_app.measureResultPrimary = L"此邊線為直線｜無半徑 (R = ∞)";
                        g_app.measureResultDetail = L"請點選圓弧邊、圓柱孔或圓角 (R角) 曲面";
                        g_app.measureCopyText.clear();
                        measured = true;
                    } else {
                        // 3-point osculating circle fallback if curve is only C1/piecewise
                        gp_Pnt pa = c.Value(u0 + (u1 - u0) * 0.25);
                        gp_Pnt pb = mid;
                        gp_Pnt pc = c.Value(u0 + (u1 - u0) * 0.75);
                        gp_Vec ab(pa, pb), bc(pb, pc), ca(pc, pa);
                        double area2 = ab.Crossed(bc).Magnitude();
                        double denom = 2.0 * area2;
                        if (denom > 1e-6) {
                            double estR = (ab.Magnitude() * bc.Magnitude() * ca.Magnitude()) / denom;
                            if (estR > 0.01 && estR < 10000.0) {
                                showRadiusOverlay(mid, false, mid, "R ~ " + FormatMmAscii(estR) + " mm", estR);
                                g_app.measureResultPrimary = L"曲線半徑｜R ≈ " + FormatMm(estR) + L" mm  |  Ø ≈ " + FormatMm(estR * 2.0) + L" mm";
                                g_app.measureResultDetail = L"自由曲線三點擬合半徑";
                                g_app.measureCopyText = L"R" + FormatMm(estR) + L" mm";
                                measured = true;
                            }
                        }
                    }
                }
            } else if (g_app.measurePick1.ShapeType() == TopAbs_FACE) {
                const TopoDS_Face face = TopoDS::Face(g_app.measurePick1);
                BRepAdaptor_Surface sf(face);

                // Use trimmed face UV bounds (not untrimmed base surface bounds!) and find a true interior point
                Standard_Real u0 = 0.0, u1 = 0.0, v0 = 0.0, v1 = 0.0;
                BRepTools::UVBounds(face, u0, u1, v0, v1);
                if (!std::isfinite(u0) || !std::isfinite(u1) || std::fabs(u1 - u0) < 1e-9) {
                    u0 = sf.FirstUParameter();
                    u1 = sf.LastUParameter();
                }
                if (!std::isfinite(v0) || !std::isfinite(v1) || std::fabs(v1 - v0) < 1e-9) {
                    v0 = sf.FirstVParameter();
                    v1 = sf.LastVParameter();
                }
                double uMid = (u0 + u1) * 0.5;
                double vMid = (v0 + v1) * 0.5;
                gp_Pnt mid = sf.Value(uMid, vMid);

                // Validate midpoint lies inside trimmed face (important for cutouts / L-shaped trimmed faces)
                try {
                    BRepTopAdaptor_FClass2d fClass(face, 1e-5);
                    if (fClass.Perform(gp_Pnt2d(uMid, vMid)) == TopAbs_OUT) {
                        double bestDist2 = 1e30;
                        for (int iu = 1; iu <= 5; ++iu) {
                            const double tu = static_cast<double>(iu) / 6.0;
                            const double u = u0 + (u1 - u0) * tu;
                            for (int iv = 1; iv <= 5; ++iv) {
                                const double tv = static_cast<double>(iv) / 6.0;
                                const double v = v0 + (v1 - v0) * tv;
                                if (fClass.Perform(gp_Pnt2d(u, v)) != TopAbs_OUT) {
                                    const double d2 = (tu - 0.5) * (tu - 0.5) + (tv - 0.5) * (tv - 0.5);
                                    if (d2 < bestDist2) {
                                        bestDist2 = d2;
                                        uMid = u;
                                        vMid = v;
                                        mid = sf.Value(u, v);
                                    }
                                }
                            }
                        }
                    }
                } catch (...) {}

                auto emitCylinder = [&](const gp_Cylinder& cyl, const wchar_t* kindLabel) {
                    const double R = cyl.Radius();
                    const gp_Ax1 ax = cyl.Axis();
                    const double tProj = gp_Vec(ax.Location(), mid).Dot(gp_Vec(ax.Direction()));
                    const gp_Pnt axisPt = ax.Location().Translated(gp_Vec(ax.Direction()) * tProj);
                    showRadiusOverlay(mid, true, axisPt,
                                      "R " + FormatMmAscii(R) + " / D " + FormatMmAscii(R * 2.0) + " mm", R);
                    g_app.measureResultPrimary = std::wstring(kindLabel) + L"｜半徑 R = " + FormatMm(R) +
                                                 L" mm  |  直徑 Ø = " + FormatMm(R * 2.0) + L" mm";
                    g_app.measureResultDetail = L"軸心座標 (" + FormatMm(axisPt.X(), 1) + L", " +
                                                FormatMm(axisPt.Y(), 1) + L", " + FormatMm(axisPt.Z(), 1) + L")";
                    g_app.measureCopyText = L"R" + FormatMm(R) + L" mm (Ø" + FormatMm(R * 2.0) + L" mm)";
                    measured = true;
                };

                auto emitSphere = [&](const gp_Sphere& sph) {
                    const double R = sph.Radius();
                    const gp_Pnt cen = sph.Location();
                    showRadiusOverlay(mid, true, cen,
                                      "SR " + FormatMmAscii(R) + " / D " + FormatMmAscii(R * 2.0) + " mm", R);
                    g_app.measureResultPrimary = L"球面｜半徑 SR = " + FormatMm(R) + L" mm  |  直徑 Ø = " + FormatMm(R * 2.0) + L" mm";
                    g_app.measureResultDetail = L"球心座標 (" + FormatMm(cen.X(), 1) + L", " +
                                                FormatMm(cen.Y(), 1) + L", " + FormatMm(cen.Z(), 1) + L")";
                    g_app.measureCopyText = L"SR" + FormatMm(R) + L" mm (Ø" + FormatMm(R * 2.0) + L" mm)";
                    measured = true;
                };

                auto emitTorus = [&](const gp_Torus& tor) {
                    const double rMin = tor.MinorRadius();
                    const double rMaj = tor.MajorRadius();
                    const gp_Ax1 ax = tor.Axis();
                    gp_Vec rel(tor.Location(), mid);
                    gp_Vec axDir(ax.Direction());
                    gp_Vec planar = rel - axDir * rel.Dot(axDir);
                    bool hasTubeCen = false;
                    gp_Pnt tubeCen = mid;
                    if (planar.Magnitude() > 1e-6) {
                        tubeCen = tor.Location().Translated(planar.Normalized() * rMaj);
                        hasTubeCen = true;
                    }
                    showRadiusOverlay(mid, hasTubeCen, tubeCen,
                                      "R " + FormatMmAscii(rMin) + " / D " + FormatMmAscii(rMin * 2.0) + " mm", rMin);
                    g_app.measureResultPrimary = L"圓角曲面｜半徑 R = " + FormatMm(rMin) + L" mm  |  直徑 Ø = " + FormatMm(rMin * 2.0) + L" mm";
                    g_app.measureResultDetail = L"圓環圓角｜掃掠大半徑 = " + FormatMm(rMaj) + L" mm";
                    g_app.measureCopyText = L"R" + FormatMm(rMin) + L" mm (Ø" + FormatMm(rMin * 2.0) + L" mm)";
                    measured = true;
                };

                const GeomAbs_SurfaceType stype = sf.GetType();
                if (stype == GeomAbs_Cylinder) {
                    emitCylinder(sf.Cylinder(), L"圓柱面");
                } else if (stype == GeomAbs_Sphere) {
                    emitSphere(sf.Sphere());
                } else if (stype == GeomAbs_Torus) {
                    emitTorus(sf.Torus());
                } else if (stype == GeomAbs_Plane) {
                    g_app.measureResultPrimary = L"此面為平面｜無半徑 (R = ∞)";
                    g_app.measureResultDetail = L"請點選圓弧邊、圓柱孔或圓角 (R角) 曲面";
                    g_app.measureCopyText.clear();
                    measured = true;
                } else if (stype == GeomAbs_Cone) {
                    const gp_Cone cone = sf.Cone();
                    const gp_Ax1 ax = cone.Axis();
                    const gp_Lin axLin(ax);
                    const double rA = axLin.Distance(sf.Value(uMid, v0));
                    const double rM = axLin.Distance(mid);
                    const double rB = axLin.Distance(sf.Value(uMid, v1));
                    const double rLo = std::min(rA, rB);
                    const double rHi = std::max(rA, rB);
                    const double tProj = gp_Vec(ax.Location(), mid).Dot(gp_Vec(ax.Direction()));
                    const gp_Pnt axisPt = ax.Location().Translated(gp_Vec(ax.Direction()) * tProj);
                    const double semiDeg = std::fabs(cone.SemiAngle()) * (180.0 / 3.14159265358979323846);
                    if (rHi - rLo <= 0.02) {
                        showRadiusOverlay(mid, true, axisPt,
                                          "R " + FormatMmAscii(rM) + " / D " + FormatMmAscii(rM * 2.0) + " mm", rM);
                        g_app.measureResultPrimary = L"圓錐面｜半徑 R = " + FormatMm(rM) + L" mm  |  直徑 Ø = " + FormatMm(rM * 2.0) + L" mm";
                        g_app.measureResultDetail = L"半錐角 " + FormatMm(semiDeg, 1) + L"°";
                        g_app.measureCopyText = L"R" + FormatMm(rM) + L" mm (Ø" + FormatMm(rM * 2.0) + L" mm)";
                    } else {
                        showRadiusOverlay(mid, true, axisPt,
                                          "R " + FormatMmAscii(rLo) + " ~ " + FormatMmAscii(rHi) + " mm", rM);
                        g_app.measureResultPrimary = L"圓錐面｜半徑 R = " + FormatMm(rLo) + L" ~ " + FormatMm(rHi) + L" mm";
                        g_app.measureResultDetail = L"中段半徑 R = " + FormatMm(rM) + L" mm（Ø " + FormatMm(rM * 2.0) + L" mm）| 半錐角 " + FormatMm(semiDeg, 1) + L"°";
                        g_app.measureCopyText = L"R" + FormatMm(rM) + L" mm (R" + FormatMm(rLo) + L"~" + FormatMm(rHi) + L" mm)";
                    }
                    measured = true;
                } else {
                    // General / Creo STEP rolling-ball fillet surface (BSpline, Revolution, Extrusion, Offset...)
                    // Step 1: Filter out truly planar B-Spline faces first
                    bool isPlanarBSpline = false;
                    try {
                        BRepLib_FindSurface finder(face, 0.01, Standard_True);
                        if (finder.Found() && !finder.Surface().IsNull()) {
                            isPlanarBSpline = true;
                        }
                    } catch (...) {}

                    if (isPlanarBSpline) {
                        g_app.measureResultPrimary = L"此面為平面｜無半徑 (R = ∞)";
                        g_app.measureResultDetail = L"請點選圓弧邊、圓柱孔或圓角 (R角) 曲面";
                        g_app.measureCopyText.clear();
                        measured = true;
                    }

                    // Step 2: Try exact analytical surface recognition (BSpline -> Cylinder / Sphere / Torus)
                    if (!measured) {
                        try {
                            TopLoc_Location loc;
                            Handle(Geom_Surface) baseSurf = BRep_Tool::Surface(face, loc);
                            const gp_Trsf trsf = loc.Transformation();
                            if (!baseSurf.IsNull() && std::fabs(trsf.ScaleFactor() - 1.0) <= 1e-6) {
                                GeomConvert_SurfToAnaSurf anaConv(baseSurf);
                                Handle(Geom_Surface) anaSurf = anaConv.ConvertToAnalytical(0.01);
                                if (!anaSurf.IsNull()) {
                                    if (auto cylS = Handle(Geom_CylindricalSurface)::DownCast(anaSurf); !cylS.IsNull()) {
                                        gp_Cylinder cyl = cylS->Cylinder();
                                        cyl.Transform(trsf);
                                        emitCylinder(cyl, L"圓角曲面");
                                    } else if (auto sphS = Handle(Geom_SphericalSurface)::DownCast(anaSurf); !sphS.IsNull()) {
                                        gp_Sphere sph = sphS->Sphere();
                                        sph.Transform(trsf);
                                        emitSphere(sph);
                                    } else if (auto torS = Handle(Geom_ToroidalSurface)::DownCast(anaSurf); !torS.IsNull()) {
                                        gp_Torus tor = torS->Torus();
                                        tor.Transform(trsf);
                                        emitTorus(tor);
                                    }
                                }
                            }
                        } catch (...) {}
                    }

                    // Step 3: Exact 7x7 interior principal curvature analysis (Creo rolling-ball R角 engine!)
                    // For any swept/drafted/corner-wrapping fillet, the dominant principal curvature kDom = 1/R_fillet!
                    if (!measured) {
                        std::vector<double> rDomSamples;
                        std::vector<double> rSecSamples;
                        rDomSamples.reserve(49);
                        rSecSamples.reserve(49);
                        int validCurvPts = 0;

                        double bestMidDist2 = 1e30;
                        double bestU = uMid, bestV = vMid;
                        gp_Pnt bestPt = mid;
                        bool hasBestNormal = false;
                        gp_Dir bestNormal(0.0, 0.0, 1.0);

                        auto runCurvatureGrid = [&](bool enforceInside) {
                            rDomSamples.clear();
                            rSecSamples.clear();
                            validCurvPts = 0;
                            bestMidDist2 = 1e30;
                            hasBestNormal = false;
                            try {
                                BRepTopAdaptor_FClass2d fClass(face, 1e-5);
                                BRepLProp_SLProps slp(sf, 2, 1e-7);
                                for (int iu = 0; iu < 7; ++iu) {
                                    const double tu = 0.08 + 0.84 * (static_cast<double>(iu) / 6.0);
                                    const double u = u0 + (u1 - u0) * tu;
                                    for (int iv = 0; iv < 7; ++iv) {
                                        const double tv = 0.08 + 0.84 * (static_cast<double>(iv) / 6.0);
                                        const double v = v0 + (v1 - v0) * tv;
                                        if (enforceInside && fClass.Perform(gp_Pnt2d(u, v)) == TopAbs_OUT) {
                                            continue;
                                        }
                                        slp.SetParameters(u, v);
                                        if (!slp.IsCurvatureDefined()) continue;
                                        const double k1 = slp.MaxCurvature();
                                        const double k2 = slp.MinCurvature();
                                        if (!std::isfinite(k1) || !std::isfinite(k2)) continue;
                                        ++validCurvPts;

                                        const double a1 = std::fabs(k1);
                                        const double a2 = std::fabs(k2);
                                        const double kDom = std::max(a1, a2);
                                        const double kSec = std::min(a1, a2);
                                        if (kDom > 1e-4 && kDom < 1e4) {
                                            rDomSamples.push_back(1.0 / kDom);
                                            if (kSec > 1e-4 && kSec < 1e4) {
                                                rSecSamples.push_back(1.0 / kSec);
                                            }
                                            const double d2 = (tu - 0.5) * (tu - 0.5) + (tv - 0.5) * (tv - 0.5);
                                            if (d2 < bestMidDist2) {
                                                bestMidDist2 = d2;
                                                bestU = u;
                                                bestV = v;
                                                bestPt = slp.Value();
                                                if (slp.IsNormalDefined()) {
                                                    bestNormal = slp.Normal();
                                                    hasBestNormal = true;
                                                }
                                            }
                                        }
                                    }
                                }
                            } catch (...) {}
                        };

                        runCurvatureGrid(true);
                        if (validCurvPts < 3) {
                            runCurvatureGrid(false);
                        }

                        if (rDomSamples.size() >= 3) {
                            std::sort(rDomSamples.begin(), rDomSamples.end());
                            const size_t n = rDomSamples.size();
                            double rMed = rDomSamples[n / 2];
                            const double rP10 = rDomSamples[n / 10];
                            const double rP90 = rDomSamples[(n * 9) / 10];
                            const bool isConstR = (rP90 - rP10) <= std::max(0.03, rMed * 0.025);

                            if (isConstR) {
                                // Cross-check with exact circular cross-section boundary edges for crisp CAD exactness
                                try {
                                    for (TopExp_Explorer exp(face, TopAbs_EDGE); exp.More(); exp.Next()) {
                                        BRepAdaptor_Curve ec(TopoDS::Edge(exp.Current()));
                                        if (ec.GetType() == GeomAbs_Circle) {
                                            const double ecR = ec.Circle().Radius();
                                            if (std::fabs(ecR - rMed) <= std::max(0.02, rMed * 0.015)) {
                                                rMed = ecR;
                                                break;
                                            }
                                        }
                                    }
                                } catch (...) {}

                                // Geometrically determine the concave side for center-of-curvature (orientation-invariant!)
                                bool hasCurvCen = false;
                                gp_Pnt curvCen = bestPt;
                                if (hasBestNormal) {
                                    const double du = (u1 - u0) * 0.02;
                                    const double dv = (v1 - v0) * 0.02;
                                    const gp_Pnt puP = sf.Value(std::clamp(bestU + du, u0, u1), bestV);
                                    const gp_Pnt puM = sf.Value(std::clamp(bestU - du, u0, u1), bestV);
                                    const gp_Pnt pvP = sf.Value(bestU, std::clamp(bestV + dv, v0, v1));
                                    const gp_Pnt pvM = sf.Value(bestU, std::clamp(bestV - dv, v0, v1));
                                    const gp_Vec nVec(bestNormal);
                                    const double sU = (gp_Vec(bestPt, puP) + gp_Vec(bestPt, puM)).Dot(nVec);
                                    const double sV = (gp_Vec(bestPt, pvP) + gp_Vec(bestPt, pvM)).Dot(nVec);
                                    const double domSign = (std::fabs(sU) >= std::fabs(sV)) ? sU : sV;
                                    if (std::fabs(domSign) > 1e-9) {
                                        const double dirSign = (domSign > 0.0) ? 1.0 : -1.0;
                                        curvCen = bestPt.Translated(nVec * (dirSign * rMed));
                                        hasCurvCen = true;
                                    }
                                }

                                showRadiusOverlay(bestPt, hasCurvCen, curvCen,
                                                  "R " + FormatMmAscii(rMed) + " / D " + FormatMmAscii(rMed * 2.0) + " mm", rMed);
                                g_app.measureResultPrimary = L"圓角曲面｜半徑 R = " + FormatMm(rMed) +
                                                             L" mm  |  直徑 Ø = " + FormatMm(rMed * 2.0) + L" mm";

                                bool showedSecondary = false;
                                if (rSecSamples.size() >= n / 2) {
                                    std::sort(rSecSamples.begin(), rSecSamples.end());
                                    const double rSecMed = rSecSamples[rSecSamples.size() / 2];
                                    if (rSecMed > rMed * 1.05 && rSecMed < 5000.0) {
                                        g_app.measureResultDetail = L"R角半徑 R = " + FormatMm(rMed) +
                                                                    L" mm  |  沿路徑曲率半徑 ≈ " + FormatMm(rSecMed) + L" mm";
                                        showedSecondary = true;
                                    }
                                }
                                if (!showedSecondary) {
                                    g_app.measureResultDetail = hasCurvCen
                                                                    ? (L"曲率中心 (" + FormatMm(curvCen.X(), 1) + L", " + FormatMm(curvCen.Y(), 1) + L", " + FormatMm(curvCen.Z(), 1) + L")")
                                                                    : L"等半徑圓角 (R角) 曲面";
                                }
                                g_app.measureCopyText = L"R" + FormatMm(rMed) + L" mm (Ø" + FormatMm(rMed * 2.0) + L" mm)";
                                measured = true;
                            } else {
                                showRadiusOverlay(bestPt, false, bestPt,
                                                  "R " + FormatMmAscii(rP10) + " ~ " + FormatMmAscii(rP90) + " mm", rMed);
                                g_app.measureResultPrimary = L"變半徑圓角｜半徑 R = " + FormatMm(rP10) + L" ~ " + FormatMm(rP90) + L" mm";
                                g_app.measureResultDetail = L"中位數半徑 R ≈ " + FormatMm(rMed) + L" mm  |  近似直徑 Ø ≈ " + FormatMm(rMed * 2.0) + L" mm";
                                g_app.measureCopyText = L"R" + FormatMm(rMed) + L" mm (R" + FormatMm(rP10) + L"~" + FormatMm(rP90) + L" mm)";
                                measured = true;
                            }
                        } else if (validCurvPts > 0 && rDomSamples.empty()) {
                            g_app.measureResultPrimary = L"此面為平面｜無半徑 (R = ∞)";
                            g_app.measureResultDetail = L"請點選圓弧邊、圓柱孔或圓角 (R角) 曲面";
                            g_app.measureCopyText.clear();
                            measured = true;
                        }
                    }

                    // Step 4: Last-resort fallback — smallest exact circular boundary edge on the face
                    if (!measured) {
                        double bestEdgeR = 1e30;
                        gp_Pnt bestEdgeCen = mid;
                        gp_Pnt bestEdgeMid = mid;
                        bool foundEdgeCircle = false;
                        try {
                            for (TopExp_Explorer exp(face, TopAbs_EDGE); exp.More(); exp.Next()) {
                                BRepAdaptor_Curve ec(TopoDS::Edge(exp.Current()));
                                if (ec.GetType() == GeomAbs_Circle) {
                                    const double r = ec.Circle().Radius();
                                    if (r > 0.005 && r < bestEdgeR) {
                                        bestEdgeR = r;
                                        bestEdgeCen = ec.Circle().Location();
                                        bestEdgeMid = ec.Value((ec.FirstParameter() + ec.LastParameter()) * 0.5);
                                        foundEdgeCircle = true;
                                    }
                                }
                            }
                        } catch (...) {}

                        if (foundEdgeCircle) {
                            showRadiusOverlay(bestEdgeMid, true, bestEdgeCen,
                                              "R " + FormatMmAscii(bestEdgeR) + " / D " + FormatMmAscii(bestEdgeR * 2.0) + " mm", bestEdgeR);
                            g_app.measureResultPrimary = L"圓角曲面｜半徑 R = " + FormatMm(bestEdgeR) +
                                                         L" mm  |  直徑 Ø = " + FormatMm(bestEdgeR * 2.0) + L" mm";
                            g_app.measureResultDetail = L"由圓角截面圓弧邊界取得";
                            g_app.measureCopyText = L"R" + FormatMm(bestEdgeR) + L" mm (Ø" + FormatMm(bestEdgeR * 2.0) + L" mm)";
                            measured = true;
                        }
                    }
                }
            }
            if (!measured) {
                g_app.measureResultPrimary = L"無法辨識此幾何半徑";
                g_app.measureResultDetail = L"請點選圓弧邊線、圓柱孔或圓角 (R角) 曲面";
                g_app.measureCopyText.clear();
            }
        } else if (g_app.measureTool == MeasureTool::Length && g_app.measurePick1.ShapeType() == TopAbs_EDGE) {
            GProp_GProps lp;
            BRepGProp::LinearProperties(g_app.measurePick1, lp);
            const double len = lp.Mass();
            BRepAdaptor_Curve c(TopoDS::Edge(g_app.measurePick1));
            const gp_Pnt p0 = c.Value(c.FirstParameter());
            const gp_Pnt p1 = c.Value(c.LastParameter());
            const gp_Pnt mid = c.Value((c.FirstParameter() + c.LastParameter()) * 0.5);
            auto lbl = CreateMeasureTextLabel(mid, "L = " + FormatMmAscii(len) + " mm", pillBg, 16.0);
            g_app.context->Display(lbl, 0, -1, Standard_False);
            g_app.measureAnnotAis.push_back(lbl);

            g_app.measureResultPrimary = L"邊線長度 L = " + FormatMm(len) + L" mm";
            g_app.measureResultDetail = L"端點差 ΔX " + FormatMm(std::fabs(p1.X() - p0.X())) +
                                        L"  |  ΔY " + FormatMm(std::fabs(p1.Y() - p0.Y())) +
                                        L"  |  ΔZ " + FormatMm(std::fabs(p1.Z() - p0.Z())) + L" mm";
            g_app.measureCopyText = FormatMm(len) + L" mm";
        } else if (g_app.measureTool == MeasureTool::Angle && !g_app.measurePick2.IsNull()) {
            gp_Dir d1, d2;
            gp_Pnt a1, a2;
            bool isPlane1 = false, isPlane2 = false;
            if (TryExtractDirectionAndAnchor(g_app.measurePick1, d1, a1, isPlane1) &&
                TryExtractDirectionAndAnchor(g_app.measurePick2, d2, a2, isPlane2)) {
                const double rawDeg = d1.Angle(d2) * (180.0 / 3.14159265358979323846);
                double acute = 0.0;
                if (isPlane1 == isPlane2) {
                    // Plane-to-Plane OR Line/Axis-to-Line/Axis (works for both adjacent & non-adjacent!)
                    acute = (rawDeg > 90.0) ? (180.0 - rawDeg) : rawDeg;
                } else {
                    // Plane-to-Line or Plane-to-Axis: complementary angle to the plane normal
                    acute = std::fabs(90.0 - rawDeg);
                }
                const double obtuse = 180.0 - acute;

                // Place label cleanly right at the closest-approach corner/midpoint (no confusing diagonal line!)
                gp_Pnt lblPos((a1.X() + a2.X()) * 0.5, (a1.Y() + a2.Y()) * 0.5, (a1.Z() + a2.Z()) * 0.5);
                BRepExtrema_DistShapeShape nearTool(g_app.measurePick1, g_app.measurePick2);
                nearTool.Perform();
                if (nearTool.IsDone() && nearTool.NbSolution() > 0) {
                    const gp_Pnt q1 = nearTool.PointOnShape1(1);
                    const gp_Pnt q2 = nearTool.PointOnShape2(1);
                    lblPos = gp_Pnt((q1.X() + q2.X()) * 0.5, (q1.Y() + q2.Y()) * 0.5, (q1.Z() + q2.Z()) * 0.5);
                }
                auto lbl = CreateMeasureTextLabel(lblPos, FormatMmAscii(acute) + " deg", pillBg, 16.0);
                g_app.context->Display(lbl, 0, -1, Standard_False);
                g_app.measureAnnotAis.push_back(lbl);

                if (acute < 0.005) {
                    g_app.measureResultPrimary = L"夾角 ∠ = 0.00°（兩參考互相平行）";
                    g_app.measureResultDetail = L"補角 = 180.00°｜按一下中鍵可清除量測下一組";
                } else {
                    g_app.measureResultPrimary = L"夾角 ∠ = " + FormatMm(acute) + L"°";
                    g_app.measureResultDetail = L"補角 = " + FormatMm(obtuse) + L"°｜按一下中鍵可清除量測下一組";
                }
                g_app.measureCopyText = FormatMm(acute) + L"°";
            } else {
                g_app.measureResultPrimary = L"所選曲面為自由曲面，無固定夾角";
                g_app.measureResultDetail = L"請改選兩個平面、圓柱軸面或直線邊（按中鍵可清除）";
            }
        }
    });
}

void HandleMeasureViewportHover(int x, int y) {
    if (!g_app.measureMode || g_app.navMode != NavMode::None || g_app.context.IsNull()) return;
    ULONGLONG now = GetTickCount64();
    if (now - g_app.measureLastHoverTick < 35) return;
    g_app.measureLastHoverTick = now;

    TopoDS_Shape hit;
    if (!PickMeasureSubShape(x, y, hit)) {
        ClearMeasureHoverVisual(true);
        return;
    }
    if (!g_app.measureHoverShape.IsNull() && g_app.measureHoverShape.IsSame(hit)) {
        return;
    }

    SafeInvoke([&]() {
        ClearMeasureHoverVisual(false);
        g_app.measureHoverShape = hit;
        g_app.measureHoverAis = CreateMeasureEntityHighlight(hit, true);
        if (!g_app.measureHoverAis.IsNull()) {
            g_app.context->Display(g_app.measureHoverAis, GetMeasureDisplayMode(hit), -1, Standard_False);
        }
        if (!g_app.view.IsNull()) {
            g_app.view->Redraw();
        }
    });
}

void HandleMeasureViewportClick(int x, int y) {
    if (!g_app.measureMode || g_app.context.IsNull()) return;

    TopoDS_Shape hit;
    if (!PickMeasureSubShape(x, y, hit)) {
        return;
    }

    // Automatically hide 整體尺寸 wireframe when starting a feature measurement so the viewport stays clean!
    if (g_app.measureShowBBox) {
        g_app.measureShowBBox = false;
        RemoveAisVector(g_app.measureBBoxAis);
        LayoutMainChildWindows();
    }

    const bool twoPickTool = (g_app.measureTool == MeasureTool::Distance || g_app.measureTool == MeasureTool::Angle);
    const bool ctrlDown = (GetKeyState(VK_CONTROL) < 0);

    SafeInvoke([&]() {
        ClearMeasureHoverVisual(false);
        g_app.measureCardCopiedFlash = false;

        if (!twoPickTool) {
            // 1-entity tools (Radius / Length): single click immediately measures
            RemoveAisVector(g_app.measurePickAis);
            RemoveAisVector(g_app.measureAnnotAis);
            g_app.measurePick1 = hit;
            g_app.measurePick2.Nullify();

            auto hl = CreateMeasureEntityHighlight(hit, false);
            if (!hl.IsNull()) {
                g_app.context->Display(hl, GetMeasureDisplayMode(hit), -1, Standard_False);
                g_app.measurePickAis.push_back(hl);
            }
            ExecuteActiveMeasurement();
        } else if (!ctrlDown || g_app.measurePick1.IsNull()) {
            // Creo workflow: Left-click WITHOUT Ctrl always selects/replaces Entity #1!
            RemoveAisVector(g_app.measurePickAis);
            RemoveAisVector(g_app.measureAnnotAis);
            g_app.measurePick1 = hit;
            g_app.measurePick2.Nullify();

            auto hl1 = CreateMeasureEntityHighlight(g_app.measurePick1, false);
            if (!hl1.IsNull()) {
                g_app.context->Display(hl1, GetMeasureDisplayMode(g_app.measurePick1), -1, Standard_False);
                g_app.measurePickAis.push_back(hl1);
            }
            SetMeasureDefaultPrompt();
        } else {
            // Creo workflow: Hold Ctrl + Left-click selects/updates Entity #2 and measures immediately!
            g_app.measurePick2 = hit;
            RemoveAisVector(g_app.measurePickAis);
            RemoveAisVector(g_app.measureAnnotAis);

            auto hl1 = CreateMeasureEntityHighlight(g_app.measurePick1, false);
            if (!hl1.IsNull()) {
                g_app.context->Display(hl1, GetMeasureDisplayMode(g_app.measurePick1), -1, Standard_False);
                g_app.measurePickAis.push_back(hl1);
            }
            auto hl2 = CreateMeasureEntityHighlight(g_app.measurePick2, false);
            if (!hl2.IsNull()) {
                g_app.context->Display(hl2, GetMeasureDisplayMode(g_app.measurePick2), -1, Standard_False);
                g_app.measurePickAis.push_back(hl2);
            }
            ExecuteActiveMeasurement();
        }

        if (!g_app.view.IsNull()) {
            g_app.view->Redraw();
        }
        RepaintMeasureBarNow();
        RepaintMeasureCardNow();
    });
}

static bool IsShapeCompatibleWithMeasureTool(const TopoDS_Shape& s, MeasureTool tool) {
    if (s.IsNull()) return false;
    const TopAbs_ShapeEnum t = s.ShapeType();
    switch (tool) {
        case MeasureTool::Distance:
            return (t == TopAbs_VERTEX || t == TopAbs_EDGE || t == TopAbs_FACE);
        case MeasureTool::Radius:
        case MeasureTool::Angle:
            return (t == TopAbs_EDGE || t == TopAbs_FACE);
        case MeasureTool::Length:
            return (t == TopAbs_EDGE);
    }
    return false;
}

void SetMeasureTool(MeasureTool tool) {
    if (!g_app.measureMode) return;
    g_app.measureTool = tool;
    g_app.measureCardCopiedFlash = false;

    // Auto-hide 整體尺寸 cage when switching to any active measurement tool to avoid visual clutter!
    if (g_app.measureShowBBox) {
        g_app.measureShowBBox = false;
        RemoveAisVector(g_app.measureBBoxAis);
        LayoutMainChildWindows();
    }

    ActivateMeasureSelectionModes();

    // Preserve currently picked entities when switching tools (e.g. Distance -> Angle on the same 2 faces!)
    const bool twoPickTool = (tool == MeasureTool::Distance || tool == MeasureTool::Angle);
    TopoDS_Shape kept1 = IsShapeCompatibleWithMeasureTool(g_app.measurePick1, tool) ? g_app.measurePick1 : TopoDS_Shape();
    TopoDS_Shape kept2 = IsShapeCompatibleWithMeasureTool(g_app.measurePick2, tool) ? g_app.measurePick2 : TopoDS_Shape();
    if (kept1.IsNull() && !kept2.IsNull()) {
        kept1 = kept2;
        kept2.Nullify();
    }
    if (!twoPickTool) {
        kept2.Nullify();
    }

    g_app.measurePick1 = kept1;
    g_app.measurePick2 = kept2;

    SafeInvoke([&]() {
        ClearMeasureHoverVisual(false);
        RemoveAisVector(g_app.measurePickAis);
        RemoveAisVector(g_app.measureAnnotAis);

        if (!g_app.measurePick1.IsNull()) {
            auto hl1 = CreateMeasureEntityHighlight(g_app.measurePick1, false);
            if (!hl1.IsNull()) {
                g_app.context->Display(hl1, GetMeasureDisplayMode(g_app.measurePick1), -1, Standard_False);
                g_app.measurePickAis.push_back(hl1);
            }
        }
        if (!g_app.measurePick2.IsNull()) {
            auto hl2 = CreateMeasureEntityHighlight(g_app.measurePick2, false);
            if (!hl2.IsNull()) {
                g_app.context->Display(hl2, GetMeasureDisplayMode(g_app.measurePick2), -1, Standard_False);
                g_app.measurePickAis.push_back(hl2);
            }
        }

        if ((!twoPickTool && !g_app.measurePick1.IsNull()) || (twoPickTool && !g_app.measurePick2.IsNull())) {
            ExecuteActiveMeasurement();
        } else {
            SetMeasureDefaultPrompt();
        }

        if (!g_app.view.IsNull()) {
            g_app.view->Redraw();
        }
    });
    RepaintMeasureBarNow();
    RepaintMeasureCardNow();
}

void ToggleMeasureBBox() {
    if (!g_app.measureMode) return;
    g_app.measureShowBBox = !g_app.measureShowBBox;
    RebuildMeasureBBoxVisual();
    const bool twoPick = (g_app.measureTool == MeasureTool::Distance || g_app.measureTool == MeasureTool::Angle);
    if (g_app.measurePick1.IsNull() || (twoPick && g_app.measurePick2.IsNull())) {
        SetMeasureDefaultPrompt();
    }
    LayoutMainChildWindows();
    if (!g_app.view.IsNull()) {
        g_app.view->Redraw();
    }
    RepaintMeasureBarNow();
    RepaintMeasureCardNow();
}

void ExitMeasureMode(bool restoreScene) {
    if (!g_app.measureMode) return;
    g_app.measureMode = false;
    g_app.measureWholeAsm = false;
    g_app.measureCardCopiedFlash = false;
    ClearMeasureHoverVisual(false);
    RemoveAisVector(g_app.measurePickAis);
    RemoveAisVector(g_app.measureAnnotAis);
    RemoveAisVector(g_app.measureBBoxAis);
    g_app.measurePick1.Nullify();
    g_app.measurePick2.Nullify();
    g_app.measureTargetParts.clear();
    g_app.measureLazySubParts.clear();

    // Restore whole-part selection mode (0) on ALL displayed assembly parts
    if (!g_app.context.IsNull()) {
        SafeInvoke([&]() {
            for (auto& p : g_app.parts) {
                if (!p.aisShape.IsNull()) {
                    g_app.context->Deactivate(p.aisShape);
                    if (p.displayed) {
                        g_app.context->Activate(p.aisShape, 0, Standard_False);
                    }
                }
            }
        });
    }

    if (g_app.hwndMeasureBar) ShowWindow(g_app.hwndMeasureBar, SW_HIDE);
    if (g_app.hwndMeasureCard) ShowWindow(g_app.hwndMeasureCard, SW_HIDE);
    LayoutMainChildWindows();

    if (restoreScene) {
        if (g_app.measureSavedVis.size() == g_app.parts.size()) {
            for (size_t i = 0; i < g_app.parts.size(); ++i) {
                g_app.parts[i].visible = (g_app.measureSavedVis[i] != 0);
            }
        }
        g_app.lineArtMode = g_app.measureSavedLineArtMode;

        SafeInvoke([&]() {
            SyncPartsVisibilityFast(false, false);
            if (g_app.measureSavedHasCamera && !g_app.view.IsNull() && !g_app.view->Camera().IsNull()) {
                auto cam = g_app.view->Camera();
                cam->SetEyeAndCenter(g_app.measureSavedEye, g_app.measureSavedCenter);
                cam->SetUp(g_app.measureSavedUp);
                cam->OrthogonalizeUp();
                cam->SetScale(g_app.measureSavedScale);
                g_app.view->ZFitAll(2.0);
            }
            ApplyShapeAppearance(false, true);
        });
        SetStatusBadge(false, L"已退出尺寸量測模式", true);
        RepaintPanelNow();
        RepaintTopBarNow();
        RepaintPartsPanelNow();
    } else {
        // Still restore full opacity on previously ghosted assembly context parts!
        ApplyShapeAppearance(false, false);
    }
}

void EnterMeasureMode(const std::vector<int>& partIds, bool wholeAsm) {
    if (g_app.isLoading.load() || g_app.parts.empty()) return;
    if (!wholeAsm && partIds.empty()) return;
    HideQuickBar();

    if (g_app.measureMode) {
        ExitMeasureMode(true);
    }

    const int nParts = static_cast<int>(g_app.parts.size());
    std::vector<int> validIds;
    if (wholeAsm) {
        if (CountVisibleParts() <= 0) {
            SetStatusBadge(false, L"畫面上目前沒有顯示中的零件可量測", true);
            return;
        }
    } else {
        for (int idx : partIds) {
            if (idx >= 0 && idx < nParts && !g_app.parts[static_cast<size_t>(idx)].shape.IsNull()) {
                validIds.push_back(idx);
            }
        }
        if (validIds.empty()) return;
    }

    // Save line-art mode; for single/multi-part Measure Mode also save visibility & camera
    g_app.measureSavedLineArtMode = g_app.lineArtMode;
    g_app.measureSavedVis.clear();
    g_app.measureSavedHasCamera = false;
    if (!wholeAsm) {
        g_app.measureSavedVis.resize(g_app.parts.size());
        for (size_t i = 0; i < g_app.parts.size(); ++i) {
            g_app.measureSavedVis[i] = g_app.parts[i].visible ? 1 : 0;
        }
        if (!g_app.view.IsNull() && !g_app.view->Camera().IsNull()) {
            auto cam = g_app.view->Camera();
            g_app.measureSavedEye = cam->Eye();
            g_app.measureSavedCenter = cam->Center();
            g_app.measureSavedUp = cam->OrthogonalizedUp();
            g_app.measureSavedScale = cam->Scale();
            g_app.measureSavedHasCamera = true;
        }
    }

    g_app.measureWholeAsm = wholeAsm;
    g_app.measureTargetParts = validIds;
    g_app.measureLazySubParts.clear();
    if (wholeAsm) {
        g_app.measurePartTitle = L"整組件";
    } else if (validIds.size() == 1) {
        g_app.measurePartTitle = g_app.parts[static_cast<size_t>(validIds[0])].name;
    } else {
        g_app.measurePartTitle = std::to_wstring(validIds.size()) + L" 個選取零件";
    }

    g_app.measureMode = true;
    g_app.measureTool = MeasureTool::Distance;
    g_app.measureShowBBox = false;
    g_app.measureCardCopiedFlash = false;

    if (!wholeAsm) {
        // Keep surrounding visible assembly parts displayed as soft translucent ghosts (do NOT hide them!)
        for (int idx : validIds) {
            g_app.parts[static_cast<size_t>(idx)].visible = true;
        }
    }
    ClearSelectedParts();
    g_app.lineArtMode = false;

    LayoutMainChildWindows();

    SafeInvoke([&]() {
        SyncPartsVisibilityFast(false, false);
        ApplyShapeAppearance(false, false);
        ActivateMeasureSelectionModes();
        RebuildMeasureBBoxVisual();
        ClearMeasureEntities(false);

        if (!wholeAsm && !g_app.view.IsNull() && !g_app.view->Camera().IsNull()) {
            // Smoothly frame the target part(s) while preserving viewing angle and keeping translucent context visible!
            Bnd_Box tbb;
            for (int idx : validIds) {
                BRepBndLib::Add(g_app.parts[static_cast<size_t>(idx)].shape, tbb);
            }
            if (!tbb.IsVoid()) {
                double x1, y1, z1, x2, y2, z2;
                tbb.Get(x1, y1, z1, x2, y2, z2);
                const gp_Pnt center((x1 + x2) * 0.5, (y1 + y2) * 0.5, (z1 + z2) * 0.5);
                const double diag = std::max(1.0, std::sqrt((x2 - x1) * (x2 - x1) +
                                                            (y2 - y1) * (y2 - y1) +
                                                            (z2 - z1) * (z2 - z1)));
                auto cam = g_app.view->Camera();
                gp_Vec eyeVec(cam->Center(), cam->Eye());
                if (eyeVec.Magnitude() < 1e-6) eyeVec = gp_Vec(1.0, -1.0, 1.0);
                eyeVec.Normalize();
                cam->SetEyeAndCenter(center.Translated(eyeVec * (diag * 2.2)), center);
                cam->SetScale(diag * 1.18);
                g_app.view->ZFitAll(2.0);
            }
            g_app.view->Redraw();
        } else if (!g_app.view.IsNull()) {
            // Whole-assembly Measure Mode: keep user's exact current camera & zoom!
            g_app.view->Redraw();
        }
    });

    SetStatusBadge(
        false,
        wholeAsm ? L"尺寸模式｜整組件（可直接點選任意零件的點 / 線 / 面量測）"
                 : (L"尺寸模式｜" + g_app.measurePartTitle + L"（其餘零件半透明顯示）"),
        true);
    RepaintPanelNow();
    RepaintTopBarNow();
    RepaintPartsPanelNow();
    RepaintMeasureBarNow();
    RepaintMeasureCardNow();
}

