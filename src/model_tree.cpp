#include "app_internal.h"

std::wstring ToLowerWStr(std::wstring s) {
    for (wchar_t& ch : s) {
        ch = static_cast<wchar_t>(towlower(ch));
    }
    return s;
}

void RebuildVisibleTreeRows() {
    g_app.visibleTreeRows.clear();
    const int n = static_cast<int>(g_app.treeNodes.size());
    if (n == 0) return;

    // Trim whitespace from search query
    std::wstring q = g_app.partsSearchQuery;
    size_t qs = 0, qe = q.size();
    while (qs < qe && iswspace(q[qs])) ++qs;
    while (qe > qs && iswspace(q[qe - 1])) --qe;
    q = ToLowerWStr(q.substr(qs, qe - qs));
    const bool filtering = !q.empty();

    std::vector<uint8_t> keep;
    if (filtering) {
        keep.assign(static_cast<size_t>(n), 0);
        for (int i = 0; i < n; ++i) {
            const TreeNode& nd = g_app.treeNodes[static_cast<size_t>(i)];
            if (ToLowerWStr(nd.name).find(q) != std::wstring::npos) {
                keep[static_cast<size_t>(i)] = 1;
                // Keep all ancestors so matching part's hierarchy stays clear
                int p = nd.parentIdx;
                while (p >= 0 && p < n && !keep[static_cast<size_t>(p)]) {
                    keep[static_cast<size_t>(p)] = 1;
                    p = g_app.treeNodes[static_cast<size_t>(p)].parentIdx;
                }
                // If an assembly matches, also keep its direct & nested descendants
                if (nd.isAssembly) {
                    std::vector<int> subStack = nd.children;
                    while (!subStack.empty()) {
                        int ci = subStack.back();
                        subStack.pop_back();
                        if (ci >= 0 && ci < n && !keep[static_cast<size_t>(ci)]) {
                            keep[static_cast<size_t>(ci)] = 1;
                            const auto& cnd = g_app.treeNodes[static_cast<size_t>(ci)];
                            for (int gci : cnd.children) subStack.push_back(gci);
                        }
                    }
                }
            }
        }
    }

    std::vector<int> stack;
    stack.reserve(static_cast<size_t>(n));
    for (int i = n - 1; i >= 0; --i) {
        if (g_app.treeNodes[static_cast<size_t>(i)].parentIdx < 0) {
            if (!filtering || keep[static_cast<size_t>(i)]) {
                stack.push_back(i);
            }
        }
    }

    while (!stack.empty()) {
        int idx = stack.back();
        stack.pop_back();
        if (idx < 0 || idx >= n) continue;
        if (filtering && !keep[static_cast<size_t>(idx)]) continue;
        g_app.visibleTreeRows.push_back(idx);
        const TreeNode& nd = g_app.treeNodes[static_cast<size_t>(idx)];
        if (nd.isAssembly && (filtering || nd.expanded) && !nd.children.empty()) {
            for (int c = static_cast<int>(nd.children.size()) - 1; c >= 0; --c) {
                int childIdx = nd.children[static_cast<size_t>(c)];
                if (!filtering || (childIdx >= 0 && childIdx < n && keep[static_cast<size_t>(childIdx)])) {
                    stack.push_back(childIdx);
                }
            }
        }
    }
}

static void CollectDescendantParts(int nodeIdx, std::vector<int>& outPartIds) {
    outPartIds.clear();
    const int n = static_cast<int>(g_app.treeNodes.size());
    if (nodeIdx < 0 || nodeIdx >= n) return;

    std::vector<int> stack;
    stack.push_back(nodeIdx);
    while (!stack.empty()) {
        int cur = stack.back();
        stack.pop_back();
        if (cur < 0 || cur >= n) continue;
        const TreeNode& nd = g_app.treeNodes[static_cast<size_t>(cur)];
        if (!nd.isAssembly) {
            if (nd.partIdx >= 0 && nd.partIdx < static_cast<int>(g_app.parts.size())) {
                outPartIds.push_back(nd.partIdx);
            }
        } else {
            for (int c = static_cast<int>(nd.children.size()) - 1; c >= 0; --c) {
                stack.push_back(nd.children[static_cast<size_t>(c)]);
            }
        }
    }
}

static int CountDescendantParts(int nodeIdx) {
    std::vector<int> ids;
    CollectDescendantParts(nodeIdx, ids);
    return static_cast<int>(ids.size());
}

// Returns 0 = all hidden, 1 = mixed/partial, 2 = all visible
static int GetTreeNodeVisState(int nodeIdx) {
    const int n = static_cast<int>(g_app.treeNodes.size());
    if (nodeIdx < 0 || nodeIdx >= n) return 0;
    const TreeNode& nd = g_app.treeNodes[static_cast<size_t>(nodeIdx)];
    if (!nd.isAssembly) {
        if (nd.partIdx >= 0 && nd.partIdx < static_cast<int>(g_app.parts.size())) {
            return g_app.parts[static_cast<size_t>(nd.partIdx)].visible ? 2 : 0;
        }
        return 0;
    }
    std::vector<int> ids;
    CollectDescendantParts(nodeIdx, ids);
    if (ids.empty()) return 0;
    int vis = 0;
    for (int pid : ids) {
        if (g_app.parts[static_cast<size_t>(pid)].visible) ++vis;
    }
    if (vis == 0) return 0;
    if (vis == static_cast<int>(ids.size())) return 2;
    return 1;
}

static bool IsTreeNodeSelected(int nodeIdx) {
    const int n = static_cast<int>(g_app.treeNodes.size());
    if (nodeIdx < 0 || nodeIdx >= n || g_app.selectedParts.empty()) return false;
    const TreeNode& nd = g_app.treeNodes[static_cast<size_t>(nodeIdx)];
    if (!nd.isAssembly) {
        return IsPartSelected(nd.partIdx);
    }
    std::vector<int> ids;
    CollectDescendantParts(nodeIdx, ids);
    if (ids.empty()) return false;
    for (int pid : ids) {
        if (!IsPartSelected(pid)) return false;
    }
    return true;
}

static int ExpandAncestorsOfPart(int partIdx) {
    if (partIdx < 0 || partIdx >= static_cast<int>(g_app.parts.size())) return -1;
    int nodeIdx = g_app.parts[static_cast<size_t>(partIdx)].treeNodeIdx;
    if (nodeIdx < 0 || nodeIdx >= static_cast<int>(g_app.treeNodes.size())) {
        // Fallback linear search if treeNodeIdx wasn't populated
        for (int i = 0; i < static_cast<int>(g_app.treeNodes.size()); ++i) {
            if (!g_app.treeNodes[static_cast<size_t>(i)].isAssembly &&
                g_app.treeNodes[static_cast<size_t>(i)].partIdx == partIdx) {
                nodeIdx = i;
                break;
            }
        }
    }
    if (nodeIdx < 0 || nodeIdx >= static_cast<int>(g_app.treeNodes.size())) return -1;

    int p = g_app.treeNodes[static_cast<size_t>(nodeIdx)].parentIdx;
    int guard = 0;
    while (p >= 0 && p < static_cast<int>(g_app.treeNodes.size()) && guard++ < 64) {
        g_app.treeNodes[static_cast<size_t>(p)].expanded = true;
        p = g_app.treeNodes[static_cast<size_t>(p)].parentIdx;
    }
    RebuildVisibleTreeRows();
    for (int r = 0; r < static_cast<int>(g_app.visibleTreeRows.size()); ++r) {
        if (g_app.visibleTreeRows[static_cast<size_t>(r)] == nodeIdx) return r;
    }
    return -1;
}

// -----------------------------------------------------------------------------
// Collapsible Right-Side Creo-Style Hierarchical Model Tree Drawer
// -----------------------------------------------------------------------------

LRESULT CALLBACK PartsSearchEditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN) {
        if (wParam == VK_ESCAPE) {
            SetWindowTextW(hwnd, L"");
            if (g_app.hwndMain) SetFocus(g_app.hwndMain);
            return 0;
        }
    } else if (msg == WM_CHAR) {
        if (wParam == 0x1B || wParam == L'\r') {
            return 0; // Suppress default system beep on Esc/Enter
        }
    } else if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS) {
        LRESULT r = g_app.origPartsSearchProc ? CallWindowProcW(g_app.origPartsSearchProc, hwnd, msg, wParam, lParam)
                                          : DefWindowProcW(hwnd, msg, wParam, lParam);
        if (g_app.hwndPartsPanel) InvalidateRect(g_app.hwndPartsPanel, nullptr, FALSE);
        InvalidateRect(hwnd, nullptr, FALSE);
        return r;
    } else if (msg == WM_PAINT) {
        LRESULT r = g_app.origPartsSearchProc ? CallWindowProcW(g_app.origPartsSearchProc, hwnd, msg, wParam, lParam)
                                          : DefWindowProcW(hwnd, msg, wParam, lParam);
        if (GetWindowTextLengthW(hwnd) == 0 && GetFocus() != hwnd) {
            HDC hdc = GetDC(hwnd);
            if (hdc) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                HFONT oldF = g_app.hPartsSearchFont ? static_cast<HFONT>(SelectObject(hdc, g_app.hPartsSearchFont)) : nullptr;
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(158, 144, 130));
                DrawTextW(hdc, L"搜尋零件名稱...", -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                if (oldF) SelectObject(hdc, oldF);
                ReleaseDC(hwnd, hdc);
            }
        }
        return r;
    }
    if (g_app.origPartsSearchProc) {
        return CallWindowProcW(g_app.origPartsSearchProc, hwnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void ComputePartsPanelLayout(int w, int h) {
    auto& P = g_app.partsLayout;
    const float pad = Sf(12.0f);
    const float cw = static_cast<float>(w) - pad * 2.0f;

    P.btnClose = {static_cast<float>(w) - pad - Sf(24.0f), Sf(10.0f), Sf(24.0f), Sf(24.0f)};

    const float actY = Sf(40.0f);
    const float actGap = Sf(6.0f);
    const float actW = (cw - actGap) * 0.5f;
    P.btnShowAll = {pad, actY, actW, Sf(26.0f)};
    P.btnHideAll = {pad + actW + actGap, actY, actW, Sf(26.0f)};

    // Live Model Tree Search Pill
    const float searchY = actY + Sf(32.0f);
    P.searchBox = {pad, searchY, cw, Sf(28.0f)};
    P.btnSearchClear = {pad + cw - Sf(24.0f), searchY + Sf(4.0f), Sf(20.0f), Sf(20.0f)};

    // Position native EDIT child inside P.searchBox (avoiding flicker when unchanged)
    if (g_app.hwndPartsSearch) {
        const int ex = static_cast<int>(std::lround(P.searchBox.x + Sf(25.0f)));
        const int ey = static_cast<int>(std::lround(P.searchBox.y + Sf(5.0f)));
        const int ew = std::max(24, static_cast<int>(std::lround(P.searchBox.w - Sf(52.0f))));
        const int eh = std::max(14, static_cast<int>(std::lround(P.searchBox.h - Sf(10.0f))));
        static int s_lastEx = -1, s_lastEy = -1, s_lastEw = -1, s_lastEh = -1;
        static float s_lastSearchDpi = -1.0f;
        if (std::fabs(s_lastSearchDpi - g_app.dpiScale) > 0.02f) {
            s_lastSearchDpi = g_app.dpiScale;
            if (g_app.hPartsSearchFont) DeleteObject(g_app.hPartsSearchFont);
            g_app.hPartsSearchFont = CreateFontW(
                -Si(12.0f), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei");
            SendMessageW(g_app.hwndPartsSearch, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.hPartsSearchFont), TRUE);
        }
        if (ex != s_lastEx || ey != s_lastEy || ew != s_lastEw || eh != s_lastEh) {
            s_lastEx = ex; s_lastEy = ey; s_lastEw = ew; s_lastEh = eh;
            MoveWindow(g_app.hwndPartsSearch, ex, ey, ew, eh, TRUE);
        }
    }

    float listTop = searchY + Sf(35.0f);

    // Selected-part(s) quick action banner when 1 or more parts are picked (隱藏 / 半透明 / 獨顯)
    const bool hasSel = !g_app.selectedParts.empty() && !g_app.parts.empty();
    if (hasSel) {
        const float selH = Sf(60.0f);
        P.selCard = {pad, listTop, cw, selH};
        P.btnSelClear = {pad + cw - Sf(24.0f), listTop + Sf(5.0f), Sf(19.0f), Sf(19.0f)};
        const float qGap = Sf(5.0f);
        const float qW = (cw - Sf(16.0f) - qGap * 2.0f) / 3.0f;
        const float qY = listTop + Sf(31.0f);
        P.btnSelToggleVis   = {pad + Sf(8.0f),                     qY, qW, Sf(22.0f)};
        P.btnSelToggleTrans = {pad + Sf(8.0f) + qW + qGap,         qY, qW, Sf(22.0f)};
        P.btnSelIsolate     = {pad + Sf(8.0f) + (qW + qGap) * 2.0f, qY, qW, Sf(22.0f)};
        listTop += selH + Sf(8.0f);
    } else {
        P.selCard = {};
        P.btnSelToggleVis = {};
        P.btnSelToggleTrans = {};
        P.btnSelIsolate = {};
        P.btnSelClear = {};
    }

    const float listH = std::max(Sf(60.0f), static_cast<float>(h) - listTop - Sf(12.0f));
    P.listRect = {pad, listTop, cw, listH};
    P.rowHeight = Sf(28.0f);

    const float contentH = static_cast<float>(g_app.visibleTreeRows.size()) * P.rowHeight + Sf(8.0f);
    g_app.partsMaxScroll = std::max(0.0f, contentH - listH);
    g_app.partsScrollY = std::clamp(g_app.partsScrollY, 0.0f, g_app.partsMaxScroll);
}

static void ScrollPartsListToRow(int visRowIdx) {
    if (visRowIdx < 0 || visRowIdx >= static_cast<int>(g_app.visibleTreeRows.size())) return;
    if (g_app.hwndPartsPanel) {
        RECT rc;
        GetClientRect(g_app.hwndPartsPanel, &rc);
        int w = std::max(1, static_cast<int>(rc.right - rc.left));
        int h = std::max(1, static_cast<int>(rc.bottom - rc.top));
        if (w > 10 && h > 10) {
            ComputePartsPanelLayout(w, h);
        }
    }
    const auto& P = g_app.partsLayout;
    const float rowCenter = static_cast<float>(visRowIdx) * P.rowHeight + P.rowHeight * 0.5f;
    const float targetScroll = rowCenter - P.listRect.h * 0.42f;
    g_app.partsScrollY = std::clamp(targetScroll, 0.0f, g_app.partsMaxScroll);
}

static void ScrollPartsListToPart(int partIdx) {
    int visRow = ExpandAncestorsOfPart(partIdx);
    if (visRow >= 0) {
        ScrollPartsListToRow(visRow);
    }
}

void HandleViewportPartLeftClick(int x, int y) {
    if (g_app.isLoading.load() || g_app.parts.empty()) return;

    if (g_app.measureMode) {
        HandleMeasureViewportClick(x, y);
        return;
    }

    const bool ctrlDown = (GetKeyState(VK_CONTROL) < 0);
    int hit = PickPartAtViewportPoint(x, y);
    if (hit >= 0 && hit < static_cast<int>(g_app.parts.size())) {
        if (ctrlDown) {
            TogglePartSelection(hit);
        } else {
            SetSingleSelectedPart(hit);
        }

        const bool wasOpen = g_app.showPartsPanel;
        if (!wasOpen && !g_app.selectedParts.empty()) {
            g_app.showPartsPanel = true;
            LayoutMainChildWindows();
        }
        if (g_app.primarySelectedPart >= 0) {
            ScrollPartsListToPart(g_app.primarySelectedPart);
        }
        RepaintTopBarNow();
        RepaintPartsPanelNow();

        std::wostringstream oss;
        if (g_app.selectedParts.empty()) {
            oss << L"已取消選取零件";
        } else if (g_app.selectedParts.size() == 1) {
            oss << L"已選取：" << g_app.parts[static_cast<size_t>(g_app.selectedParts[0])].name;
        } else {
            oss << L"已多選 " << g_app.selectedParts.size() << L" 個零件";
        }
        SetStatusBadge(false, oss.str(), true);

        if (wasOpen || g_app.selectedParts.empty()) {
            RecompositeFromCache();
        }

        if (!g_app.selectedParts.empty()) {
            ShowQuickBarAtViewportPoint(x, y);
        } else {
            HideQuickBar();
        }
    } else {
        HideQuickBar();
        if (!ctrlDown && !g_app.selectedParts.empty()) {
            // Clicked empty canvas without Ctrl -> clear selection highlight cleanly
            ClearSelectedParts();
            RepaintPartsPanelNow();
            RecompositeFromCache(L"已取消選取零件");
        }
    }
}

void HandleViewportPartRightClick(int x, int y) {
    if (g_app.isLoading.load() || g_app.parts.empty() || !g_app.hwndViewGL) return;
    HideQuickBar();

    POINT pt = {x, y};
    ClientToScreen(g_app.hwndViewGL, &pt);

    if (g_app.measureMode) {
        constexpr UINT CMD_M_CLEAR = 201;
        constexpr UINT CMD_M_BBOX  = 202;
        constexpr UINT CMD_M_EXIT  = 203;
        std::vector<ThemedMenuItem> items = {
            {CMD_M_CLEAR, L"清除目前量測標註（或按中鍵）", ThemedMenuIcon::ClearSel, false},
            {CMD_M_BBOX,  g_app.measureShowBBox ? L"隱藏整體尺寸 (L×W×H)" : L"顯示整體尺寸 (L×W×H)",
             ThemedMenuIcon::Measure, false},
            {0, L"", ThemedMenuIcon::None, false},
            {CMD_M_EXIT,  L"退出尺寸量測模式 (Esc)", ThemedMenuIcon::ShowAll, true}
        };
        UINT cmd = ShowThemedPopupMenu(g_app.hwndMain, pt, items, false);
        if (cmd == CMD_M_CLEAR) {
            ClearMeasureEntities(true);
        } else if (cmd == CMD_M_BBOX) {
            ToggleMeasureBBox();
        } else if (cmd == CMD_M_EXIT) {
            ExitMeasureMode(true);
        }
        return;
    }

    int hit = PickPartAtViewportPoint(x, y);

    constexpr UINT CMD_LOCATE      = 101;
    constexpr UINT CMD_HIDE        = 102;
    constexpr UINT CMD_ISOLATE     = 103;
    constexpr UINT CMD_CLEAR_SEL   = 104;
    constexpr UINT CMD_SHOW_ALL    = 105;
    constexpr UINT CMD_MEASURE     = 106;
    constexpr UINT CMD_TRANSPARENT = 107;

    std::vector<ThemedMenuItem> items;

    if (hit >= 0 && hit < static_cast<int>(g_app.parts.size())) {
        // Preserve multi-selection when right-clicking one of the already selected parts!
        if (!IsPartSelected(hit)) {
            if (GetKeyState(VK_CONTROL) < 0) {
                TogglePartSelection(hit);
            } else {
                SetSingleSelectedPart(hit);
            }
        }
        if (g_app.showPartsPanel) {
            ScrollPartsListToPart(hit);
            RepaintPartsPanelNow();
        }
        RecompositeFromCache();

        const size_t selN = g_app.selectedParts.size();
        const bool allTrans = (selN > 0 && CountTransparentPartsIn(g_app.selectedParts) == static_cast<int>(selN));
        if (selN > 1) {
            std::wostringstream sHide, sTrans, sIso, sMeas;
            sHide  << L"隱藏已選取的 " << selN << L" 個零件";
            sTrans << (allTrans ? L"恢復這 " : L"設為半透明（") << selN << (allTrans ? L" 個零件為不透明" : L" 個零件）");
            sIso   << L"獨顯已選取的 " << selN << L" 個零件（並自動置中）";
            sMeas  << L"尺寸模式｜量測這 " << selN << L" 個零件";
            items.push_back({CMD_HIDE,        sHide.str(),  ThemedMenuIcon::Hide,        false});
            items.push_back({CMD_TRANSPARENT, sTrans.str(), ThemedMenuIcon::Transparent, false});
            items.push_back({CMD_ISOLATE,     sIso.str(),   ThemedMenuIcon::Isolate,     false});
            items.push_back({CMD_MEASURE,     sMeas.str(),  ThemedMenuIcon::Measure,     true});
            items.push_back({0, L"", ThemedMenuIcon::None, false});
            items.push_back({CMD_CLEAR_SEL, L"取消全部選取", ThemedMenuIcon::ClearSel, false});
            items.push_back({CMD_SHOW_ALL,  L"顯示全部零件", ThemedMenuIcon::ShowAll,  false});
        } else {
            const std::wstring& nm = g_app.parts[static_cast<size_t>(hit)].name;
            items.push_back({CMD_LOCATE,      L"在模型樹中定位：" + nm,                   ThemedMenuIcon::Locate,      false});
            items.push_back({0, L"", ThemedMenuIcon::None, false});
            items.push_back({CMD_HIDE,        L"隱藏此零件",                               ThemedMenuIcon::Hide,        false});
            items.push_back({CMD_TRANSPARENT, allTrans ? L"恢復此零件不透明" : L"設為半透明（透視內部）",
                             ThemedMenuIcon::Transparent, false});
            items.push_back({CMD_ISOLATE,     L"獨顯此零件（並自動置中）",                 ThemedMenuIcon::Isolate,     false});
            items.push_back({CMD_MEASURE,     L"尺寸模式（量測此零件）",                   ThemedMenuIcon::Measure,     true});
            items.push_back({0, L"", ThemedMenuIcon::None, false});
            items.push_back({CMD_SHOW_ALL,    L"顯示全部零件",                             ThemedMenuIcon::ShowAll,     false});
        }
    } else if (!g_app.selectedParts.empty()) {
        const size_t selN = g_app.selectedParts.size();
        const bool allTrans = (CountTransparentPartsIn(g_app.selectedParts) == static_cast<int>(selN));
        std::wostringstream sHide, sTrans, sIso, sMeas;
        sHide  << L"隱藏已選取的 " << selN << L" 個零件";
        sTrans << (allTrans ? L"恢復已選取零件為不透明" : L"將已選取零件設為半透明");
        sIso   << L"獨顯已選取的 " << selN << L" 個零件";
        sMeas  << L"尺寸模式｜量測已選取零件";
        items.push_back({CMD_HIDE,        sHide.str(),  ThemedMenuIcon::Hide,        false});
        items.push_back({CMD_TRANSPARENT, sTrans.str(), ThemedMenuIcon::Transparent, false});
        items.push_back({CMD_ISOLATE,     sIso.str(),   ThemedMenuIcon::Isolate,     false});
        items.push_back({CMD_MEASURE,     sMeas.str(),  ThemedMenuIcon::Measure,     true});
        items.push_back({0, L"", ThemedMenuIcon::None, false});
        items.push_back({CMD_CLEAR_SEL, L"取消全部選取", ThemedMenuIcon::ClearSel, false});
        items.push_back({CMD_SHOW_ALL,  L"顯示全部零件", ThemedMenuIcon::ShowAll,  false});
    } else {
        items.push_back({CMD_SHOW_ALL, L"顯示全部零件", ThemedMenuIcon::ShowAll, false});
    }

    UINT cmd = ShowThemedPopupMenu(g_app.hwndMain, pt, items, false);

    if (cmd == CMD_LOCATE && hit >= 0) {
        if (!g_app.showPartsPanel) {
            g_app.showPartsPanel = true;
            LayoutMainChildWindows();
        }
        ScrollPartsListToPart(hit);
        RepaintTopBarNow();
        RepaintPartsPanelNow();
    } else if (cmd == CMD_HIDE && !g_app.selectedParts.empty()) {
        for (int idx : g_app.selectedParts) {
            if (idx >= 0 && idx < static_cast<int>(g_app.parts.size())) {
                g_app.parts[static_cast<size_t>(idx)].visible = false;
            }
        }
        if (g_app.showPartsPanel && g_app.primarySelectedPart >= 0) {
            ScrollPartsListToPart(g_app.primarySelectedPart);
        }
        RepaintTopBarNow();
        RepaintPartsPanelNow();
        SchedulePartsVisibilityApply(false, L"隱藏零件");
    } else if (cmd == CMD_TRANSPARENT && !g_app.selectedParts.empty()) {
        TogglePartsTransparency(g_app.selectedParts);
    } else if (cmd == CMD_ISOLATE && !g_app.selectedParts.empty()) {
        for (int i = 0; i < static_cast<int>(g_app.parts.size()); ++i) {
            g_app.parts[static_cast<size_t>(i)].visible = IsPartSelected(i);
        }
        if (g_app.showPartsPanel && g_app.primarySelectedPart >= 0) {
            ScrollPartsListToPart(g_app.primarySelectedPart);
        }
        RepaintTopBarNow();
        RepaintPartsPanelNow();
        SchedulePartsVisibilityApply(true, L"獨顯零件");
    } else if (cmd == CMD_MEASURE && !g_app.selectedParts.empty()) {
        std::vector<int> targets = g_app.selectedParts;
        EnterMeasureMode(targets);
    } else if (cmd == CMD_CLEAR_SEL) {
        ClearSelectedParts();
        RepaintPartsPanelNow();
        RecompositeFromCache(L"已取消選取零件");
    } else if (cmd == CMD_SHOW_ALL) {
        for (auto& p : g_app.parts) p.visible = true;
        RepaintTopBarNow();
        RepaintPartsPanelNow();
        SchedulePartsVisibilityApply(true, L"顯示全部零件");
    }
}

void HandlePartsMouseWheel(WPARAM wParam) {
    if (g_app.partsMaxScroll <= 0.5f || !g_app.hwndPartsPanel) return;
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    float step = -static_cast<float>(delta) * Sf(0.45f);
    float next = std::clamp(g_app.partsScrollY + step, 0.0f, g_app.partsMaxScroll);
    if (std::fabs(next - g_app.partsScrollY) > 0.5f) {
        g_app.partsScrollY = next;
        InvalidateRect(g_app.hwndPartsPanel, nullptr, FALSE);
    }
}

static float GetTreeRowIndentX(int depth) {
    const float indentStep = Sf(13.0f);
    return g_app.partsLayout.listRect.x + Sf(7.0f) + static_cast<float>(std::min(depth, 6)) * indentStep;
}

static UiRect GetPartIsolateRect(int visRowIdx) {
    const auto& P = g_app.partsLayout;
    const float ry = P.listRect.y + Sf(4.0f) + static_cast<float>(visRowIdx) * P.rowHeight - g_app.partsScrollY;
    const float btnW = Sf(38.0f);
    const float btnH = Sf(19.0f);
    return {P.listRect.x + P.listRect.w - btnW - Sf(10.0f), ry + (P.rowHeight - btnH) * 0.5f, btnW, btnH};
}

// Creo-inspired miniature 3D isometric stacked blocks icon for Assemblies (.asm)
static void DrawCreoAssemblyIcon(Gdiplus::Graphics& g, float x, float y, float sz, bool dimmed) {
    const BYTE a = dimmed ? 120 : 255;
    Gdiplus::SolidBrush topYel(Gdiplus::Color(a, 255, 206, 86));
    Gdiplus::SolidBrush leftOrg(Gdiplus::Color(a, 242, 114, 34));
    Gdiplus::SolidBrush rightOrg(Gdiplus::Color(a, 206, 74, 18));
    Gdiplus::SolidBrush subTop(Gdiplus::Color(a, 152, 198, 232));
    Gdiplus::SolidBrush subSide(Gdiplus::Color(a, 86, 134, 176));
    Gdiplus::Pen edgePen(Gdiplus::Color(a, 92, 48, 18), Sf(1.0f));
    edgePen.SetLineJoin(Gdiplus::LineJoinRound);

    // Lower-right secondary component cube
    float bx = x + sz * 0.34f, by = y + sz * 0.36f, bs = sz * 0.62f;
    Gdiplus::PointF bTop[4] = {
        {bx + bs * 0.5f, by},
        {bx + bs,        by + bs * 0.28f},
        {bx + bs * 0.5f, by + bs * 0.56f},
        {bx,             by + bs * 0.28f}
    };
    Gdiplus::PointF bRight[4] = {
        {bx + bs * 0.5f, by + bs * 0.56f},
        {bx + bs,        by + bs * 0.28f},
        {bx + bs,        by + bs * 0.78f},
        {bx + bs * 0.5f, by + bs}
    };
    Gdiplus::PointF bLeft[4] = {
        {bx,             by + bs * 0.28f},
        {bx + bs * 0.5f, by + bs * 0.56f},
        {bx + bs * 0.5f, by + bs},
        {bx,             by + bs * 0.78f}
    };
    g.FillPolygon(&subTop, bTop, 4);
    g.FillPolygon(&subSide, bLeft, 4);
    g.FillPolygon(&subSide, bRight, 4);
    g.DrawPolygon(&edgePen, bTop, 4);
    g.DrawPolygon(&edgePen, bLeft, 4);
    g.DrawPolygon(&edgePen, bRight, 4);

    // Upper-left primary warm-orange assembly block
    float ax = x + sz * 0.02f, ay = y + sz * 0.04f, as = sz * 0.64f;
    Gdiplus::PointF aTop[4] = {
        {ax + as * 0.5f, ay},
        {ax + as,        ay + as * 0.28f},
        {ax + as * 0.5f, ay + as * 0.56f},
        {ax,             ay + as * 0.28f}
    };
    Gdiplus::PointF aLeft[4] = {
        {ax,             ay + as * 0.28f},
        {ax + as * 0.5f, ay + as * 0.56f},
        {ax + as * 0.5f, ay + as},
        {ax,             ay + as * 0.76f}
    };
    Gdiplus::PointF aRight[4] = {
        {ax + as * 0.5f, ay + as * 0.56f},
        {ax + as,        ay + as * 0.28f},
        {ax + as,        ay + as * 0.76f},
        {ax + as * 0.5f, ay + as}
    };
    g.FillPolygon(&topYel, aTop, 4);
    g.FillPolygon(&leftOrg, aLeft, 4);
    g.FillPolygon(&rightOrg, aRight, 4);
    g.DrawPolygon(&edgePen, aTop, 4);
    g.DrawPolygon(&edgePen, aLeft, 4);
    g.DrawPolygon(&edgePen, aRight, 4);
}

// Creo-inspired crisp single 3D isometric cube icon for Parts (.prt)
static void DrawCreoPartIcon(Gdiplus::Graphics& g, float x, float y, float sz, bool dimmed) {
    const BYTE a = dimmed ? 115 : 255;
    Gdiplus::SolidBrush topBr(Gdiplus::Color(a, 186, 214, 238));
    Gdiplus::SolidBrush leftBr(Gdiplus::Color(a, 118, 160, 198));
    Gdiplus::SolidBrush rightBr(Gdiplus::Color(a, 78, 118, 156));
    Gdiplus::Pen edgePen(Gdiplus::Color(a, 46, 74, 102), Sf(1.05f));
    edgePen.SetLineJoin(Gdiplus::LineJoinRound);

    float pad = sz * 0.08f;
    float cx = x + pad, cy = y + pad, cs = sz - pad * 2.0f;
    Gdiplus::PointF pTop[4] = {
        {cx + cs * 0.5f, cy},
        {cx + cs,        cy + cs * 0.27f},
        {cx + cs * 0.5f, cy + cs * 0.54f},
        {cx,             cy + cs * 0.27f}
    };
    Gdiplus::PointF pLeft[4] = {
        {cx,             cy + cs * 0.27f},
        {cx + cs * 0.5f, cy + cs * 0.54f},
        {cx + cs * 0.5f, cy + cs},
        {cx,             cy + cs * 0.74f}
    };
    Gdiplus::PointF pRight[4] = {
        {cx + cs * 0.5f, cy + cs * 0.54f},
        {cx + cs,        cy + cs * 0.27f},
        {cx + cs,        cy + cs * 0.74f},
        {cx + cs * 0.5f, cy + cs}
    };
    g.FillPolygon(&topBr, pTop, 4);
    g.FillPolygon(&leftBr, pLeft, 4);
    g.FillPolygon(&rightBr, pRight, 4);
    g.DrawPolygon(&edgePen, pTop, 4);
    g.DrawPolygon(&edgePen, pLeft, 4);
    g.DrawPolygon(&edgePen, pRight, 4);
}

static void HitTestPartsPanel(
    float x, float y,
    PartsActionId& outAct, int& outRow,
    bool& outIsolate, bool& outCheckbox, bool& outChevron)
{
    outAct = PartsActionId::None;
    outRow = -1;
    outIsolate = false;
    outCheckbox = false;
    outChevron = false;

    const auto& P = g_app.partsLayout;
    if (P.btnClose.Contains(x, y))        { outAct = PartsActionId::CloseDrawer; return; }
    if (P.btnShowAll.Contains(x, y))      { outAct = PartsActionId::ShowAll; return; }
    if (P.btnHideAll.Contains(x, y))      { outAct = PartsActionId::HideAll; return; }
    if (!g_app.partsSearchQuery.empty() && P.btnSearchClear.Contains(x, y)) {
        outAct = PartsActionId::ClearSearch;
        return;
    }
    if (P.btnSelClear.Contains(x, y))       { outAct = PartsActionId::SelClear; return; }
    if (P.btnSelToggleVis.Contains(x, y))   { outAct = PartsActionId::SelToggleVis; return; }
    if (P.btnSelToggleTrans.Contains(x, y)) { outAct = PartsActionId::SelToggleTrans; return; }
    if (P.btnSelIsolate.Contains(x, y))     { outAct = PartsActionId::SelIsolate; return; }

    if (P.listRect.Contains(x, y) && !g_app.visibleTreeRows.empty()) {
        float relY = y - (P.listRect.y + Sf(4.0f)) + g_app.partsScrollY;
        int idx = static_cast<int>(std::floor(relY / P.rowHeight));
        if (idx >= 0 && idx < static_cast<int>(g_app.visibleTreeRows.size())) {
            outRow = idx;
            const int nodeIdx = g_app.visibleTreeRows[static_cast<size_t>(idx)];
            const TreeNode& nd = g_app.treeNodes[static_cast<size_t>(nodeIdx)];

            UiRect isoRc = GetPartIsolateRect(idx);
            outIsolate = isoRc.Contains(x, y);

            const float x0 = GetTreeRowIndentX(nd.depth);
            const float chevW = Sf(15.0f);
            const float cbX = x0 + chevW;
            const float cbSz = Sf(15.0f);
            if (nd.isAssembly && !nd.children.empty() && x >= x0 - Sf(3.0f) && x <= x0 + chevW) {
                outChevron = true;
            } else if (x >= cbX - Sf(1.0f) && x <= cbX + cbSz + Sf(2.0f)) {
                outCheckbox = true;
            }
        }
    }
}

static void PaintPartsPanel(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = std::max(1, static_cast<int>(rc.right - rc.left));
    int h = std::max(1, static_cast<int>(rc.bottom - rc.top));
    ComputePartsPanelLayout(w, h);

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        Gdiplus::SolidBrush bgBr(kColSidebarBg);
        g.FillRectangle(&bgBr, 0, 0, w, h);
        Gdiplus::Pen divPen(kColDivider, 1.0f);
        g.DrawLine(&divPen, 0.0f, 0.0f, 0.0f, static_cast<float>(h));

        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::Font fTitle(&ff, Sf(13.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBtn(&ff, Sf(11.4f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fAsm(&ff, Sf(11.8f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fPart(&ff, Sf(11.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fMini(&ff, Sf(10.3f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        const auto& P = g_app.partsLayout;
        const float pad = Sf(12.0f);

        Gdiplus::StringFormat sfLeft;
        sfLeft.SetAlignment(Gdiplus::StringAlignmentNear);
        sfLeft.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sfLeft.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sfLeft.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        Gdiplus::StringFormat sfCenter;
        sfCenter.SetAlignment(Gdiplus::StringAlignmentCenter);
        sfCenter.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        Gdiplus::SolidBrush darkBr(kColDark);
        Gdiplus::SolidBrush partTxtBr(Gdiplus::Color(255, 58, 49, 42));
        Gdiplus::SolidBrush orangeTxtBr(kColOrangeText);
        Gdiplus::SolidBrush mutedBr(Gdiplus::Color(255, 148, 134, 120));
        Gdiplus::SolidBrush whiteBr(kColWhite);

        // Header title + visible count (Creo Model Tree style)
        const int totalP = static_cast<int>(g_app.parts.size());
        const int visP = CountVisibleParts();
        std::wostringstream hdr;
        hdr << L"模型樹  " << visP << L"/" << totalP;
        g.DrawString(hdr.str().c_str(), -1, &fTitle,
                     Gdiplus::RectF(pad, Sf(9.0f), static_cast<float>(w) - pad * 2.0f - Sf(28.0f), Sf(26.0f)),
                     &sfLeft, &darkBr);

        // Close button
        bool closeHov = (g_app.partsActionHover == PartsActionId::CloseDrawer);
        DrawPillButton(g, P.btnClose, L"✕", fBtn,
                       closeHov ? kColOrangeSoft : kColCardBg,
                       closeHov ? kColOrange : kColCardBorder,
                       closeHov ? kColOrangeText : kColDark, true);

        // Show All / Hide All action pills
        bool saHov = (g_app.partsActionHover == PartsActionId::ShowAll);
        bool haHov = (g_app.partsActionHover == PartsActionId::HideAll);
        DrawPillButton(g, P.btnShowAll, L"全部顯示", fBtn,
                       saHov ? kColOrange : kColCardBg,
                       saHov ? kColOrange : kColCardBorder,
                       saHov ? kColWhite : kColDark, !saHov);
        DrawPillButton(g, P.btnHideAll, L"全部隱藏", fBtn,
                       haHov ? kColDark : kColCardBg,
                       haHov ? kColDark : kColCardBorder,
                       haHov ? kColWhite : kColDark, !haHov);

        // Live Model Tree Search Pill (magnifying glass + native EDIT + clear ✕)
        if (P.searchBox.h > 1.0f) {
            const bool searchFocused = (g_app.hwndPartsSearch && GetFocus() == g_app.hwndPartsSearch);
            FillRoundRect(g, P.searchBox, Sf(10.0f), kColWhite);
            DrawRoundRectBorder(g, P.searchBox, Sf(10.0f),
                                searchFocused ? kColOrange : kColCardBorder,
                                searchFocused ? Sf(1.5f) : Sf(1.2f));

            // Crisp vector magnifying glass icon on left
            const float gx = P.searchBox.x + Sf(13.0f);
            const float gy = P.searchBox.y + P.searchBox.h * 0.5f - Sf(1.0f);
            const float gr = Sf(4.2f);
            Gdiplus::Pen glassPen(searchFocused ? kColOrange : Gdiplus::Color(255, 142, 128, 114), Sf(1.55f));
            glassPen.SetStartCap(Gdiplus::LineCapRound);
            glassPen.SetEndCap(Gdiplus::LineCapRound);
            g.DrawEllipse(&glassPen, gx - gr, gy - gr, gr * 2.0f, gr * 2.0f);
            g.DrawLine(&glassPen, gx + gr * 0.72f, gy + gr * 0.72f, gx + gr * 1.45f, gy + gr * 1.45f);

            if (!g_app.partsSearchQuery.empty()) {
                bool scHov = (g_app.partsActionHover == PartsActionId::ClearSearch);
                DrawPillButton(g, P.btnSearchClear, L"✕", fMini,
                               scHov ? kColOrangeSoft : kColSidebarBg,
                               scHov ? kColOrange : kColCardBorder,
                               scHov ? kColOrangeText : kColDark, false);
            }
        }

        // Selected-part(s) quick action card (supports single part, sub-assembly, or Ctrl multi-selection!)
        if (!g_app.selectedParts.empty() && totalP > 0 && P.selCard.h > 1.0f) {
            FillRoundRect(g, P.selCard, Sf(11.0f), kColOrangeSoft);
            DrawRoundRectBorder(g, P.selCard, Sf(11.0f), kColOrange, 1.3f);

            const size_t selN = g_app.selectedParts.size();
            const int visSelN = CountVisibleSelectedParts();
            const int transSelN = CountTransparentPartsIn(g_app.selectedParts);
            const bool allTrans = (transSelN == static_cast<int>(selN) && selN > 0);
            std::wstring bannerTitle;
            if (selN == 1 && g_app.selectedParts[0] >= 0 && g_app.selectedParts[0] < totalP) {
                bannerTitle = g_app.parts[static_cast<size_t>(g_app.selectedParts[0])].name;
            } else {
                std::wostringstream sTitle;
                sTitle << L"已選取 " << selN << L" 個零件";
                bannerTitle = sTitle.str();
            }

            Gdiplus::SolidBrush dotBr(kColOrange);
            g.FillEllipse(&dotBr, P.selCard.x + Sf(9.0f), P.selCard.y + Sf(11.0f), Sf(7.0f), Sf(7.0f));
            g.DrawString(bannerTitle.c_str(), -1, &fAsm,
                         Gdiplus::RectF(P.selCard.x + Sf(20.0f), P.selCard.y + Sf(4.0f),
                                        P.selCard.w - Sf(46.0f), Sf(21.0f)),
                         &sfLeft, &orangeTxtBr);

            bool clrHov = (g_app.partsActionHover == PartsActionId::SelClear);
            DrawPillButton(g, P.btnSelClear, L"✕", fMini,
                           clrHov ? kColOrange : kColCardBg,
                           kColOrange, clrHov ? kColWhite : kColOrangeText, !clrHov);

            bool tvHov = (g_app.partsActionHover == PartsActionId::SelToggleVis);
            bool trHov = (g_app.partsActionHover == PartsActionId::SelToggleTrans);
            bool siHov = (g_app.partsActionHover == PartsActionId::SelIsolate);

            const std::wstring tvLbl = (visSelN > 0) ? L"隱藏" : L"顯示";
            const std::wstring trLbl = allTrans ? L"不透明" : L"半透明";
            const std::wstring isoLbl = L"獨顯";

            DrawPillButton(g, P.btnSelToggleVis, tvLbl, fMini,
                           tvHov ? kColDark : kColCardBg,
                           tvHov ? kColDark : kColOrange,
                           tvHov ? kColWhite : kColDark, !tvHov);
            DrawPillButton(g, P.btnSelToggleTrans, trLbl, fMini,
                           (allTrans || trHov) ? kColDark : kColCardBg,
                           (allTrans || trHov) ? kColDark : kColOrange,
                           (allTrans || trHov) ? kColWhite : kColDark, !(allTrans || trHov));
            DrawPillButton(g, P.btnSelIsolate, isoLbl, fMini,
                           siHov ? kColOrangeHover : kColOrange,
                           kColOrange, kColWhite, false);
        }

        // Scrollable Creo Model Tree card
        FillRoundRect(g, P.listRect, Sf(13.0f), kColCardBg);
        DrawRoundRectBorder(g, P.listRect, Sf(13.0f), kColCardBorder, 1.2f);

        Gdiplus::Region prevClip;
        g.GetClip(&prevClip);
        g.SetClip(Gdiplus::RectF(P.listRect.x + 2.0f, P.listRect.y + 2.0f,
                                 P.listRect.w - 4.0f, P.listRect.h - 4.0f));

        const int totalRows = static_cast<int>(g_app.visibleTreeRows.size());
        if (totalRows == 0) {
            const wchar_t* emptyMsg = g_app.partsSearchQuery.empty() ? L"尚無模型樹資料" : L"找不到符合的零件";
            g.DrawString(emptyMsg, -1, &fAsm,
                         Gdiplus::RectF(P.listRect.x, P.listRect.y, P.listRect.w, Sf(48.0f)),
                         &sfCenter, &mutedBr);
        } else {
            const int firstRow = std::max(0, static_cast<int>(std::floor(g_app.partsScrollY / P.rowHeight)) - 1);
            const int visCount = static_cast<int>(std::ceil(P.listRect.h / P.rowHeight)) + 2;
            const int lastRow = std::min(totalRows - 1, firstRow + visCount);

            Gdiplus::Pen guidePen(Gdiplus::Color(255, 224, 212, 198), Sf(1.0f));

            for (int r = firstRow; r <= lastRow; ++r) {
                const int nodeIdx = g_app.visibleTreeRows[static_cast<size_t>(r)];
                const TreeNode& nd = g_app.treeNodes[static_cast<size_t>(nodeIdx)];
                const float ry = P.listRect.y + Sf(4.0f) + static_cast<float>(r) * P.rowHeight - g_app.partsScrollY;
                const bool hov = (r == g_app.partsHoverRow);
                const bool sel = IsTreeNodeSelected(nodeIdx);
                const int visState = GetTreeNodeVisState(nodeIdx); // 0=hidden, 1=partial, 2=all visible
                const bool isUserTrans = (!nd.isAssembly && nd.partIdx >= 0 && nd.partIdx < totalP &&
                                          g_app.parts[static_cast<size_t>(nd.partIdx)].userTransparent);

                bool isIsolated = false;
                if (!nd.isAssembly && nd.partIdx >= 0 && nd.partIdx < totalP) {
                    isIsolated = (visP == 1 && g_app.parts[static_cast<size_t>(nd.partIdx)].visible);
                } else if (nd.isAssembly && visState == 2) {
                    int descN = CountDescendantParts(nodeIdx);
                    isIsolated = (descN > 0 && descN == visP && visP < totalP);
                }

                // Row highlight pill
                if (sel) {
                    UiRect rowBg = {P.listRect.x + Sf(5.0f), ry + Sf(1.0f), P.listRect.w - Sf(12.0f), P.rowHeight - Sf(2.0f)};
                    FillRoundRect(g, rowBg, Sf(7.0f), kColOrangeSoft);
                    UiRect bar = {P.listRect.x + Sf(5.0f), ry + Sf(4.5f), Sf(3.0f), P.rowHeight - Sf(9.0f)};
                    FillRoundRect(g, bar, Sf(1.5f), kColOrange);
                } else if (hov) {
                    UiRect rowBg = {P.listRect.x + Sf(5.0f), ry + Sf(1.0f), P.listRect.w - Sf(12.0f), P.rowHeight - Sf(2.0f)};
                    FillRoundRect(g, rowBg, Sf(7.0f), kColSidebarBg);
                } else if (nd.isAssembly && nd.depth == 0) {
                    UiRect rowBg = {P.listRect.x + Sf(5.0f), ry + Sf(1.0f), P.listRect.w - Sf(12.0f), P.rowHeight - Sf(2.0f)};
                    FillRoundRect(g, rowBg, Sf(7.0f), Gdiplus::Color(255, 252, 245, 236));
                }

                // Subtle vertical tree guide lines for ancestor depths
                const int clampedDepth = std::min(nd.depth, 6);
                for (int d = 0; d < clampedDepth; ++d) {
                    float gx = GetTreeRowIndentX(d) + Sf(6.5f);
                    g.DrawLine(&guidePen, gx, ry, gx, ry + P.rowHeight);
                }

                const float x0 = GetTreeRowIndentX(nd.depth);
                const float midY = ry + P.rowHeight * 0.5f;

                // 1. Expand / Collapse Chevron for Assemblies
                if (nd.isAssembly && !nd.children.empty()) {
                    bool chevHov = (hov && g_app.partsHoverChevron);
                    Gdiplus::SolidBrush chevBr(chevHov ? kColOrange : Gdiplus::Color(255, 132, 114, 96));
                    float cx = x0 + Sf(6.5f);
                    if (nd.expanded) {
                        Gdiplus::PointF tri[3] = {
                            {cx - Sf(3.8f), midY - Sf(2.0f)},
                            {cx + Sf(3.8f), midY - Sf(2.0f)},
                            {cx,            midY + Sf(3.0f)}
                        };
                        g.FillPolygon(&chevBr, tri, 3);
                    } else {
                        Gdiplus::PointF tri[3] = {
                            {cx - Sf(2.0f), midY - Sf(3.8f)},
                            {cx + Sf(3.0f), midY},
                            {cx - Sf(2.0f), midY + Sf(3.8f)}
                        };
                        g.FillPolygon(&chevBr, tri, 3);
                    }
                } else if (nd.depth > 0) {
                    // Subtle horizontal branch tick connecting to parent guide line
                    float gx = GetTreeRowIndentX(nd.depth - 1) + Sf(6.5f);
                    g.DrawLine(&guidePen, gx, midY, x0 + Sf(11.0f), midY);
                }

                // 2. Tri-state Rounded Visibility Checkbox (2=checked, 1=partial dash, 0=unchecked)
                const float cbSz = Sf(15.0f);
                const float cbX = x0 + Sf(15.0f);
                UiRect cbRc = {cbX, ry + (P.rowHeight - cbSz) * 0.5f, cbSz, cbSz};
                if (visState == 2) {
                    FillRoundRect(g, cbRc, Sf(4.0f), kColOrange);
                    Gdiplus::Pen chkPen(kColWhite, Sf(1.9f));
                    chkPen.SetStartCap(Gdiplus::LineCapRound);
                    chkPen.SetEndCap(Gdiplus::LineCapRound);
                    chkPen.SetLineJoin(Gdiplus::LineJoinRound);
                    Gdiplus::PointF pts[3] = {
                        {cbRc.x + Sf(3.2f), cbRc.y + Sf(7.8f)},
                        {cbRc.x + Sf(6.3f), cbRc.y + Sf(11.0f)},
                        {cbRc.x + Sf(11.8f), cbRc.y + Sf(4.3f)}
                    };
                    g.DrawLines(&chkPen, pts, 3);
                } else if (visState == 1) {
                    FillRoundRect(g, cbRc, Sf(4.0f), kColOrangeSoft);
                    DrawRoundRectBorder(g, cbRc, Sf(4.0f), kColOrange, Sf(1.4f));
                    Gdiplus::Pen dashPen(kColOrange, Sf(2.0f));
                    dashPen.SetStartCap(Gdiplus::LineCapRound);
                    dashPen.SetEndCap(Gdiplus::LineCapRound);
                    g.DrawLine(&dashPen, cbRc.x + Sf(3.6f), cbRc.y + cbSz * 0.5f,
                               cbRc.x + cbSz - Sf(3.6f), cbRc.y + cbSz * 0.5f);
                } else {
                    FillRoundRect(g, cbRc, Sf(4.0f), kColWhite);
                    DrawRoundRectBorder(g, cbRc, Sf(4.0f), kColToggleOff, Sf(1.4f));
                }

                // 3. Creo-Style Assembly (.asm) vs Part (.prt) Vector Icon
                const float icoSz = Sf(14.5f);
                const float icoX = cbX + cbSz + Sf(5.0f);
                const float icoY = ry + (P.rowHeight - icoSz) * 0.5f;
                if (nd.isAssembly) {
                    DrawCreoAssemblyIcon(g, icoX, icoY, icoSz, visState == 0);
                } else {
                    DrawCreoPartIcon(g, icoX, icoY, icoSz, visState == 0 || isUserTrans);
                }

                // 4. Node Label + optional translucent badge + Isolate ("獨顯") mini pill
                UiRect isoRc = GetPartIsolateRect(r);
                const bool showIso = hov || sel || isIsolated;
                float textRight = showIso ? (isoRc.x - Sf(5.0f)) : (P.listRect.x + P.listRect.w - Sf(10.0f));
                if (isUserTrans) {
                    const float trW = Sf(20.0f);
                    const float trH = Sf(16.0f);
                    UiRect trBadge = {textRight - trW, ry + (P.rowHeight - trH) * 0.5f, trW, trH};
                    FillRoundRect(g, trBadge, Sf(5.0f), Gdiplus::Color(255, 232, 240, 248));
                    DrawRoundRectBorder(g, trBadge, Sf(5.0f), Gdiplus::Color(255, 128, 166, 204), Sf(1.0f));
                    Gdiplus::SolidBrush trTxtBr(Gdiplus::Color(255, 48, 92, 138));
                    g.DrawString(L"透", -1, &fMini,
                                 Gdiplus::RectF(trBadge.x, trBadge.y, trBadge.w, trBadge.h),
                                 &sfCenter, &trTxtBr);
                    textRight = trBadge.x - Sf(4.0f);
                }
                const float textX = icoX + icoSz + Sf(5.0f);

                std::wstring dispName = nd.name;
                if (nd.isAssembly) {
                    int descCount = CountDescendantParts(nodeIdx);
                    if (descCount > 0) {
                        dispName += L" (" + std::to_wstring(descCount) + L")";
                    }
                }

                Gdiplus::SolidBrush* rowTxtBr =
                    (visState == 0) ? &mutedBr : (sel ? &orangeTxtBr : (nd.isAssembly ? &darkBr : &partTxtBr));
                g.DrawString(dispName.c_str(), -1, nd.isAssembly ? &fAsm : &fPart,
                             Gdiplus::RectF(textX, ry, std::max(Sf(20.0f), textRight - textX), P.rowHeight),
                             &sfLeft, rowTxtBr);

                if (showIso) {
                    bool isoHov = (hov && g_app.partsHoverIsolate);
                    Gdiplus::Color iBg = isIsolated ? kColDark : (isoHov ? kColOrange : (sel ? kColWhite : kColOrangeSoft));
                    Gdiplus::Color iTc = (isIsolated || isoHov) ? kColWhite : kColOrangeText;
                    DrawPillButton(g, isoRc, L"獨顯", fMini, iBg, kColOrange, iTc, sel && !isIsolated && !isoHov);
                }
            }
        }

        // Subtle warm scrollbar thumb inside list card
        if (g_app.partsMaxScroll > 1.0f) {
            float totalH = P.listRect.h + g_app.partsMaxScroll;
            float thumbH = std::max(Sf(24.0f), P.listRect.h * (P.listRect.h / totalH));
            float thumbY = P.listRect.y + Sf(4.0f) +
                           (g_app.partsScrollY / g_app.partsMaxScroll) * (P.listRect.h - thumbH - Sf(8.0f));
            UiRect thumbRc = {P.listRect.x + P.listRect.w - Sf(6.5f), thumbY, Sf(4.0f), thumbH};
            FillRoundRect(g, thumbRc, Sf(2.0f), Gdiplus::Color(165, 200, 172, 145));
        }

        g.SetClip(&prevClip);
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

LRESULT CALLBACK PartsPanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintPartsPanel(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CTLCOLOREDIT: {
            if (reinterpret_cast<HWND>(lParam) == g_app.hwndPartsSearch) {
                HDC hdcEdit = reinterpret_cast<HDC>(wParam);
                SetTextColor(hdcEdit, RGB(34, 29, 25));
                SetBkColor(hdcEdit, RGB(255, 255, 255));
                return reinterpret_cast<LRESULT>(g_app.hPartsSearchBg);
            }
            break;
        }
        case WM_COMMAND: {
            if (LOWORD(wParam) == IDC_PARTS_SEARCH_EDIT && HIWORD(wParam) == EN_CHANGE && g_app.hwndPartsSearch) {
                wchar_t buf[128] = {};
                GetWindowTextW(g_app.hwndPartsSearch, buf, 127);
                std::wstring nextQ(buf);
                if (nextQ != g_app.partsSearchQuery) {
                    g_app.partsSearchQuery = nextQ;
                    RebuildVisibleTreeRows();
                    g_app.partsScrollY = 0.0f;
                    g_app.partsHoverRow = -1;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            }
            break;
        }
        case WM_MOUSEWHEEL: {
            HandlePartsMouseWheel(wParam);
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT) {
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hwnd, &pt);
                if (g_app.resizingPartsPanel || pt.x <= Si(6.0f)) {
                    SetCursor(LoadCursor(nullptr, IDC_SIZEWE));
                    return TRUE;
                }
                bool interactive = (g_app.partsActionHover != PartsActionId::None || g_app.partsHoverRow >= 0);
                SetCursor(LoadCursor(nullptr, interactive ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            if (g_app.resizingPartsPanel) {
                POINT pt;
                GetCursorPos(&pt);
                const float deltaLogical = static_cast<float>(g_app.partsResizeStartX - pt.x) / std::max(0.5f, g_app.dpiScale);
                const float nextW = std::clamp(g_app.partsResizeStartLogicalW + deltaLogical, 220.0f, 520.0f);
                if (std::fabs(nextW - g_app.partsPanelLogicalW) >= 0.5f) {
                    g_app.partsPanelLogicalW = nextW;
                    LayoutMainChildWindows();
                }
                return 0;
            }
            if (!g_app.trackingPartsPanel) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                g_app.trackingPartsPanel = true;
            }
            PartsActionId act;
            int row;
            bool iso, cb, chev;
            HitTestPartsPanel(static_cast<float>(GET_X_LPARAM(lParam)),
                              static_cast<float>(GET_Y_LPARAM(lParam)),
                              act, row, iso, cb, chev);
            if (act != g_app.partsActionHover || row != g_app.partsHoverRow ||
                iso != g_app.partsHoverIsolate || cb != g_app.partsHoverCheckbox ||
                chev != g_app.partsHoverChevron) {
                g_app.partsActionHover = act;
                g_app.partsHoverRow = row;
                g_app.partsHoverIsolate = iso;
                g_app.partsHoverCheckbox = cb;
                g_app.partsHoverChevron = chev;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP:
        case WM_CAPTURECHANGED: {
            if (g_app.resizingPartsPanel) {
                g_app.resizingPartsPanel = false;
                if (GetCapture() == hwnd) ReleaseCapture();
                if (g_app.lineArtMode) ScheduleRecomposite(90);
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            g_app.trackingPartsPanel = false;
            g_app.partsActionHover = PartsActionId::None;
            g_app.partsHoverRow = -1;
            g_app.partsHoverIsolate = false;
            g_app.partsHoverCheckbox = false;
            g_app.partsHoverChevron = false;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_RBUTTONDOWN: {
            if (g_app.isLoading.load()) return 0;
            HideQuickBar();
            PartsActionId act;
            int row;
            bool iso, cb, chev;
            const int lx = GET_X_LPARAM(lParam);
            const int ly = GET_Y_LPARAM(lParam);
            HitTestPartsPanel(static_cast<float>(lx), static_cast<float>(ly), act, row, iso, cb, chev);
            if (row < 0 || row >= static_cast<int>(g_app.visibleTreeRows.size())) return 0;

            const int nodeIdx = g_app.visibleTreeRows[static_cast<size_t>(row)];
            const TreeNode& nd = g_app.treeNodes[static_cast<size_t>(nodeIdx)];
            std::vector<int> targetIds;
            CollectDescendantParts(nodeIdx, targetIds);
            if (targetIds.empty()) return 0;

            if (!IsTreeNodeSelected(nodeIdx)) {
                g_app.selectedParts = targetIds;
                g_app.primarySelectedPart = targetIds.front();
                InvalidateRect(hwnd, nullptr, FALSE);
                RecompositeFromCache();
            } else {
                targetIds = g_app.selectedParts;
            }

            const int visN = CountVisibleSelectedParts();
            const int transN = CountTransparentPartsIn(targetIds);
            const bool allTrans = (transN == static_cast<int>(targetIds.size()));

            constexpr UINT CMD_T_VIS   = 301;
            constexpr UINT CMD_T_TRANS = 302;
            constexpr UINT CMD_T_ISO   = 303;
            constexpr UINT CMD_T_MEAS  = 304;
            constexpr UINT CMD_T_ALL   = 305;

            std::vector<ThemedMenuItem> items = {
                {CMD_T_VIS,   (visN > 0) ? L"隱藏選取零件" : L"顯示選取零件", ThemedMenuIcon::Hide, false},
                {CMD_T_TRANS, allTrans ? L"恢復不透明" : L"設為半透明",       ThemedMenuIcon::Transparent, false},
                {CMD_T_ISO,   L"獨顯此項目",                                  ThemedMenuIcon::Isolate, false},
            };
            if (!g_app.measureMode) {
                items.push_back({CMD_T_MEAS, L"尺寸模式（量測此項目）", ThemedMenuIcon::Measure, true});
            }
            items.push_back({0, L"", ThemedMenuIcon::None, false});
            items.push_back({CMD_T_ALL, L"顯示全部零件", ThemedMenuIcon::ShowAll, false});

            POINT pt = {lx, ly};
            ClientToScreen(hwnd, &pt);
            UINT cmd = ShowThemedPopupMenu(g_app.hwndMain, pt, items, false);
            if (cmd == CMD_T_VIS) {
                const bool targetVis = (visN == 0);
                const int n = static_cast<int>(g_app.parts.size());
                for (int idx : targetIds) {
                    if (idx >= 0 && idx < n) g_app.parts[static_cast<size_t>(idx)].visible = targetVis;
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                RepaintTopBarNow();
                SchedulePartsVisibilityApply(
                    false, g_app.measureMode ? L"" : (targetVis ? L"顯示零件" : L"隱藏零件"));
            } else if (cmd == CMD_T_TRANS) {
                TogglePartsTransparency(targetIds);
            } else if (cmd == CMD_T_ISO) {
                for (int i = 0; i < static_cast<int>(g_app.parts.size()); ++i) {
                    g_app.parts[static_cast<size_t>(i)].visible =
                        (std::find(targetIds.begin(), targetIds.end(), i) != targetIds.end());
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                RepaintTopBarNow();
                SchedulePartsVisibilityApply(
                    !g_app.measureMode,
                    g_app.measureMode ? L"" : (nd.isAssembly ? L"獨顯組件" : L"獨顯零件"));
            } else if (cmd == CMD_T_MEAS && !g_app.measureMode) {
                EnterMeasureMode(targetIds);
            } else if (cmd == CMD_T_ALL) {
                for (auto& p : g_app.parts) p.visible = true;
                InvalidateRect(hwnd, nullptr, FALSE);
                RepaintTopBarNow();
                SchedulePartsVisibilityApply(!g_app.measureMode, g_app.measureMode ? L"" : L"顯示全部零件");
            }
            return 0;
        }
        case WM_LBUTTONDBLCLK: {
            if (g_app.isLoading.load()) return 0;
            PartsActionId act;
            int row;
            bool iso, cb, chev;
            HitTestPartsPanel(static_cast<float>(GET_X_LPARAM(lParam)),
                              static_cast<float>(GET_Y_LPARAM(lParam)),
                              act, row, iso, cb, chev);
            if (row >= 0 && row < static_cast<int>(g_app.visibleTreeRows.size()) && !iso && !cb) {
                int nodeIdx = g_app.visibleTreeRows[static_cast<size_t>(row)];
                TreeNode& nd = g_app.treeNodes[static_cast<size_t>(nodeIdx)];
                if (nd.isAssembly && !nd.children.empty()) {
                    nd.expanded = !nd.expanded;
                    RebuildVisibleTreeRows();
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            if (GET_X_LPARAM(lParam) <= Si(6.0f)) {
                POINT pt;
                GetCursorPos(&pt);
                g_app.resizingPartsPanel = true;
                g_app.partsResizeStartX = pt.x;
                g_app.partsResizeStartLogicalW = g_app.partsPanelLogicalW;
                SetCapture(hwnd);
                return 0;
            }
            if (g_app.isLoading.load()) return 0;
            HideQuickBar();
            PartsActionId act;
            int row;
            bool iso, cb, chev;
            HitTestPartsPanel(static_cast<float>(GET_X_LPARAM(lParam)),
                              static_cast<float>(GET_Y_LPARAM(lParam)),
                              act, row, iso, cb, chev);
            if (act == PartsActionId::CloseDrawer) {
                g_app.showPartsPanel = false;
                LayoutMainChildWindows();
                RepaintTopBarNow();
            } else if (act == PartsActionId::ClearSearch) {
                if (g_app.hwndPartsSearch) {
                    SetWindowTextW(g_app.hwndPartsSearch, L"");
                    SetFocus(g_app.hwndPartsSearch);
                } else {
                    g_app.partsSearchQuery.clear();
                    RebuildVisibleTreeRows();
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            } else if (act == PartsActionId::ShowAll) {
                for (auto& p : g_app.parts) p.visible = true;
                InvalidateRect(hwnd, nullptr, FALSE);
                RepaintTopBarNow();
                SchedulePartsVisibilityApply(!g_app.measureMode, g_app.measureMode ? L"" : L"顯示全部零件");
            } else if (act == PartsActionId::HideAll) {
                for (auto& p : g_app.parts) p.visible = false;
                InvalidateRect(hwnd, nullptr, FALSE);
                RepaintTopBarNow();
                SchedulePartsVisibilityApply(false, g_app.measureMode ? L"" : L"隱藏全部零件");
            } else if (act == PartsActionId::SelClear) {
                ClearSelectedParts();
                InvalidateRect(hwnd, nullptr, FALSE);
                RecompositeFromCache(L"已取消選取零件");
            } else if (act == PartsActionId::SelToggleVis && !g_app.selectedParts.empty()) {
                const bool targetVis = (CountVisibleSelectedParts() == 0);
                const int n = static_cast<int>(g_app.parts.size());
                for (int idx : g_app.selectedParts) {
                    if (idx >= 0 && idx < n) {
                        g_app.parts[static_cast<size_t>(idx)].visible = targetVis;
                    }
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                RepaintTopBarNow();
                SchedulePartsVisibilityApply(
                    false,
                    g_app.measureMode ? L"" : (targetVis ? L"顯示選取零件" : L"隱藏選取零件"));
            } else if (act == PartsActionId::SelToggleTrans && !g_app.selectedParts.empty()) {
                TogglePartsTransparency(g_app.selectedParts);
            } else if (act == PartsActionId::SelIsolate && !g_app.selectedParts.empty()) {
                for (int i = 0; i < static_cast<int>(g_app.parts.size()); ++i) {
                    g_app.parts[static_cast<size_t>(i)].visible = IsPartSelected(i);
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                RepaintTopBarNow();
                SchedulePartsVisibilityApply(!g_app.measureMode, g_app.measureMode ? L"" : L"獨顯選取零件");
            } else if (row >= 0 && row < static_cast<int>(g_app.visibleTreeRows.size())) {
                const int nodeIdx = g_app.visibleTreeRows[static_cast<size_t>(row)];
                TreeNode& nd = g_app.treeNodes[static_cast<size_t>(nodeIdx)];
                const bool ctrlDown = (GetKeyState(VK_CONTROL) < 0);
                const bool shiftDown = (GetKeyState(VK_SHIFT) < 0);

                if (chev && nd.isAssembly && !nd.children.empty()) {
                    nd.expanded = !nd.expanded;
                    RebuildVisibleTreeRows();
                    InvalidateRect(hwnd, nullptr, FALSE);
                } else if (iso) {
                    // Isolate single part OR entire sub-assembly (and auto-zoom when outside Measure Mode)
                    std::vector<int> targetIds;
                    CollectDescendantParts(nodeIdx, targetIds);
                    if (!targetIds.empty()) {
                        if (!g_app.measureMode) {
                            g_app.selectedParts = targetIds;
                            g_app.primarySelectedPart = targetIds.front();
                        }
                        for (int i = 0; i < static_cast<int>(g_app.parts.size()); ++i) {
                            g_app.parts[static_cast<size_t>(i)].visible =
                                (std::find(targetIds.begin(), targetIds.end(), i) != targetIds.end());
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                        RepaintTopBarNow();
                        SchedulePartsVisibilityApply(
                            !g_app.measureMode,
                            g_app.measureMode ? L"" : (nd.isAssembly ? L"獨顯組件" : L"獨顯零件"));
                    }
                } else if (cb) {
                    // Checkbox toggles single part OR entire sub-assembly without interrupting Measure Mode!
                    std::vector<int> targetIds;
                    CollectDescendantParts(nodeIdx, targetIds);
                    if (!targetIds.empty()) {
                        int visState = GetTreeNodeVisState(nodeIdx);
                        bool targetVis = (visState != 2); // If all visible -> hide all; if hidden/partial -> show all
                        for (int pid : targetIds) {
                            g_app.parts[static_cast<size_t>(pid)].visible = targetVis;
                        }
                        if (!g_app.measureMode && !nd.isAssembly && nd.partIdx >= 0 && !IsPartSelected(nd.partIdx)) {
                            SetSingleSelectedPart(nd.partIdx);
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                        RepaintTopBarNow();
                        SchedulePartsVisibilityApply(
                            false,
                            g_app.measureMode ? L"" : (targetVis ? L"顯示零件" : L"隱藏零件"));
                    }
                } else {
                    // Clicking row label: selects part or all parts in sub-assembly (with Ctrl/Shift support!)
                    if (!nd.isAssembly && nd.partIdx >= 0) {
                        if (ctrlDown) {
                            TogglePartSelection(nd.partIdx);
                        } else if (shiftDown && g_app.primarySelectedPart >= 0) {
                            // Range-select leaf parts across visible rows between anchor and clicked row
                            int anchorRow = -1;
                            for (int vr = 0; vr < static_cast<int>(g_app.visibleTreeRows.size()); ++vr) {
                                const TreeNode& vnd = g_app.treeNodes[static_cast<size_t>(g_app.visibleTreeRows[static_cast<size_t>(vr)])];
                                if (!vnd.isAssembly && vnd.partIdx == g_app.primarySelectedPart) {
                                    anchorRow = vr;
                                    break;
                                }
                            }
                            if (anchorRow >= 0) {
                                g_app.selectedParts.clear();
                                int lo = std::min(anchorRow, row), hi = std::max(anchorRow, row);
                                for (int vr = lo; vr <= hi; ++vr) {
                                    const TreeNode& vnd = g_app.treeNodes[static_cast<size_t>(g_app.visibleTreeRows[static_cast<size_t>(vr)])];
                                    if (!vnd.isAssembly && vnd.partIdx >= 0) {
                                        g_app.selectedParts.push_back(vnd.partIdx);
                                    }
                                }
                                g_app.primarySelectedPart = nd.partIdx;
                            } else {
                                SetSingleSelectedPart(nd.partIdx);
                            }
                        } else {
                            SetSingleSelectedPart(nd.partIdx);
                        }
                    } else if (nd.isAssembly) {
                        std::vector<int> descIds;
                        CollectDescendantParts(nodeIdx, descIds);
                        if (!descIds.empty()) {
                            if (ctrlDown) {
                                bool allSel = IsTreeNodeSelected(nodeIdx);
                                if (allSel) {
                                    for (int pid : descIds) {
                                        auto it = std::find(g_app.selectedParts.begin(), g_app.selectedParts.end(), pid);
                                        if (it != g_app.selectedParts.end()) g_app.selectedParts.erase(it);
                                    }
                                    g_app.primarySelectedPart = g_app.selectedParts.empty() ? -1 : g_app.selectedParts.back();
                                } else {
                                    for (int pid : descIds) {
                                        if (!IsPartSelected(pid)) g_app.selectedParts.push_back(pid);
                                    }
                                    g_app.primarySelectedPart = descIds.front();
                                }
                            } else {
                                g_app.selectedParts = descIds;
                                g_app.primarySelectedPart = descIds.front();
                            }
                        }
                    }

                    InvalidateRect(hwnd, nullptr, FALSE);
                    std::wostringstream oss;
                    if (g_app.selectedParts.empty()) {
                        oss << L"已取消選取零件";
                    } else if (nd.isAssembly && !ctrlDown) {
                        oss << L"已選取組件：" << nd.name << L" (" << g_app.selectedParts.size() << L" 零件)";
                    } else if (g_app.selectedParts.size() == 1) {
                        oss << L"已選取：" << g_app.parts[static_cast<size_t>(g_app.selectedParts[0])].name;
                    } else {
                        oss << L"已多選 " << g_app.selectedParts.size() << L" 個零件";
                    }
                    SetStatusBadge(false, oss.str(), true);
                    RecompositeFromCache();
                }
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

