#include "app_internal.h"
#include "cat_sprite.h"

AppState g_app;

// -----------------------------------------------------------------------------
// Crash Resilience: Windows SEH + OCCT Standard_Failure + C++ Exception Guards
// -----------------------------------------------------------------------------

void WriteDiagLog(const std::string& msg) {
    try {
        wchar_t tmpDir[MAX_PATH] = {};
        DWORD n = GetTempPathW(MAX_PATH, tmpDir);
        if (n > 0 && n < MAX_PATH) {
            std::filesystem::path logPath = std::filesystem::path(tmpDir) / L"ID_LineViewer_OCCT.log";
            std::ofstream ofs(logPath, std::ios::app);
            if (ofs.is_open()) {
                ofs << msg << "\n";
            }
        }
    } catch (...) {
    }
}

bool CallWithSEH(void (*fn)(void*), void* ctx, DWORD* outCode) {
    __try {
        fn(ctx);
        if (outCode) *outCode = 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (outCode) *outCode = GetExceptionCode();
        return false;
    }
}


static LONG WINAPI AppUnhandledExceptionFilter(EXCEPTION_POINTERS* ep) {
    std::ostringstream oss;
    oss << "Unhandled SEH Exception code=0x" << std::hex << std::uppercase
        << (ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionCode : 0);
    WriteDiagLog(oss.str());
    return EXCEPTION_EXECUTE_HANDLER;
}

// -----------------------------------------------------------------------------
// Real-Time Progress Stream Buffer & OCCT Message_ProgressIndicator
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Helpers: DPI, Windows 11 Deeper Warm Sand Title Bar, Cat Sprite, Formatting
// -----------------------------------------------------------------------------

static void EnablePerMonitorDpiAwareness() {
    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (!hUser32) return;
    using SetDpiCtxFn = BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);
    auto fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(hUser32, "SetProcessDpiAwarenessContext"));
    if (fn) {
        fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
}

void ApplyThemedTitleBar(HWND hwnd) {
    HMODULE hDwm = LoadLibraryW(L"dwmapi.dll");
    if (!hDwm) return;
    using DwmSetAttrFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    auto fn = reinterpret_cast<DwmSetAttrFn>(GetProcAddress(hDwm, "DwmSetWindowAttribute"));
    if (fn) {
        // Deeper warm toasted-sand title bar (#E8D5BE) for clear visual contrast against #FAF3E8 sidebar
        constexpr DWORD kDwmwaBorderColor  = 34;
        constexpr DWORD kDwmwaCaptionColor = 35;
        constexpr DWORD kDwmwaTextColor    = 36;
        COLORREF captionCol = RGB(232, 213, 190);
        COLORREF textCol    = RGB(28, 25, 22);
        COLORREF borderCol  = RGB(210, 188, 162);
        fn(hwnd, kDwmwaCaptionColor, &captionCol, sizeof(captionCol));
        fn(hwnd, kDwmwaTextColor, &textCol, sizeof(textCol));
        fn(hwnd, kDwmwaBorderColor, &borderCol, sizeof(borderCol));
    }
    FreeLibrary(hDwm);
}

static void LoadEmbeddedCatSprite() {
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, sizeof(kCatSpritePng));
    if (!hMem) return;
    void* dst = GlobalLock(hMem);
    if (!dst) {
        GlobalFree(hMem);
        return;
    }
    memcpy(dst, kCatSpritePng, sizeof(kCatSpritePng));
    GlobalUnlock(hMem);

    IStream* stream = nullptr;
    if (SUCCEEDED(CreateStreamOnHGlobal(hMem, TRUE, &stream)) && stream) {
        Gdiplus::Bitmap* bmp = Gdiplus::Bitmap::FromStream(stream);
        if (bmp && bmp->GetLastStatus() == Gdiplus::Ok) {
            g_app.catSprite = bmp;
            g_app.catSpriteStream = stream;
            return;
        }
        delete bmp;
        stream->Release();
    } else {
        GlobalFree(hMem);
    }
}

static void FreeEmbeddedCatSprite() {
    delete g_app.catSprite;
    g_app.catSprite = nullptr;
    if (g_app.catSpriteStream) {
        g_app.catSpriteStream->Release();
        g_app.catSpriteStream = nullptr;
    }
}


static float QuerySystemDpiScale() {
    HDC hdc = GetDC(nullptr);
    int dpiX = hdc ? GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc) ReleaseDC(nullptr, hdc);
    return std::max(1.0f, dpiX / 96.0f);
}

static float QueryWindowDpiScale(HWND hwnd) {
    if (hwnd) {
        HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
        if (hUser32) {
            using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
            auto fn = reinterpret_cast<GetDpiForWindowFn>(GetProcAddress(hUser32, "GetDpiForWindow"));
            if (fn) {
                UINT dpi = fn(hwnd);
                if (dpi >= 72 && dpi <= 480) {
                    return static_cast<float>(dpi) / 96.0f;
                }
            }
        }
    }
    return QuerySystemDpiScale();
}


std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], len, nullptr, nullptr);
    return out;
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (len <= 0) {
        len = MultiByteToWideChar(CP_ACP, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
        if (len <= 0) return std::wstring(s.begin(), s.end());
        std::wstring out(static_cast<size_t>(len), L'\0');
        MultiByteToWideChar(CP_ACP, 0, s.c_str(), static_cast<int>(s.size()), &out[0], len);
        return out;
    }
    std::wstring out(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &out[0], len);
    return out;
}

std::wstring FormatFloat1(float val) {
    std::wostringstream oss;
    oss << std::fixed << std::setprecision(1) << val;
    return oss.str();
}

void RepaintPanelNow() {
    if (!g_app.hwndPanel) return;
    InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
    UpdateWindow(g_app.hwndPanel);
}

void RepaintTopBarNow() {
    if (!g_app.hwndTopBar) return;
    InvalidateRect(g_app.hwndTopBar, nullptr, FALSE);
    UpdateWindow(g_app.hwndTopBar);
}

void RepaintPartsPanelNow() {
    if (!g_app.hwndPartsPanel || !g_app.showPartsPanel) return;
    InvalidateRect(g_app.hwndPartsPanel, nullptr, FALSE);
    UpdateWindow(g_app.hwndPartsPanel);
}

void SetStatusBadge(bool busy, const std::wstring& text, bool repaintImmediately) {
    g_app.statusBusy = busy;
    g_app.statusBadgeText = text;
    if (repaintImmediately) {
        RepaintPanelNow();
    } else if (g_app.hwndPanel) {
        InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
    }
}

static LRESULT CALLBACK CompositeWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (g_app.hasComposite && !g_app.compBGRA.empty() &&
                g_app.compWidth > 0 && g_app.compHeight > 0) {
                BITMAPINFO bmi = {};
                bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                bmi.bmiHeader.biWidth = g_app.compWidth;
                bmi.bmiHeader.biHeight = -g_app.compHeight;
                bmi.bmiHeader.biPlanes = 1;
                bmi.bmiHeader.biBitCount = 32;
                bmi.bmiHeader.biCompression = BI_RGB;
                SetDIBitsToDevice(
                    hdc, 0, 0,
                    static_cast<DWORD>(g_app.compWidth),
                    static_cast<DWORD>(g_app.compHeight),
                    0, 0, 0, static_cast<UINT>(g_app.compHeight),
                    g_app.compBGRA.data(), &bmi, DIB_RGB_COLORS);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MBUTTONDOWN:
            HandleMiddleDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_LBUTTONDOWN:
            BeginPendingViewportClick(true, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_RBUTTONDOWN:
            BeginPendingViewportClick(false, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_MOUSEWHEEL: {
            POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(g_app.hwndViewGL, &pt);
            HandleViewMouseWheel(wParam, pt.x, pt.y);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK ViewGLWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            SafeInvoke([&]() {
                if (!g_app.view.IsNull()) g_app.view->Redraw();
            });
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SIZE: {
            HideCompositeOverlay();
            SafeInvoke([&]() {
                if (!g_app.view.IsNull()) {
                    g_app.view->MustBeResized();
                    g_app.view->Redraw();
                    ScheduleRecomposite(150);
                }
            });
            return 0;
        }
        case WM_TIMER: {
            if (wParam == TIMER_RECOMPOSITE) {
                KillTimer(hwnd, TIMER_RECOMPOSITE);
                if (g_app.navMode != NavMode::None) {
                    return 0;
                }
                MSG peek;
                if (PeekMessageW(&peek, nullptr, WM_MOUSEWHEEL, WM_MOUSEWHEEL, PM_NOREMOVE)) {
                    ScheduleRecomposite(g_app.lineArtMode ? 220 : 160);
                    return 0;
                }
                UpdateCompositeView();
                return 0;
            }
            break;
        }
        case WM_MBUTTONDOWN: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            if (g_app.measureMode) {
                g_app.pendingMClick = true;
                g_app.downX = x;
                g_app.downY = y;
                SetFocus(hwnd);
                SetCapture(hwnd);
            } else {
                HandleMiddleDown(x, y);
            }
            return 0;
        }
        case WM_LBUTTONDOWN:
            BeginPendingViewportClick(true, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_RBUTTONDOWN:
            BeginPendingViewportClick(false, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_MBUTTONUP: {
            if (g_app.pendingMClick) {
                g_app.pendingMClick = false;
                ReleaseCapture();
                if (g_app.measureMode) {
                    ClearMeasureEntities(true);
                    SetStatusBadge(false, L"已清除量測，可直接點選下一組", true);
                }
            } else {
                FinishNavInteraction();
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            if (g_app.pendingLClick) {
                g_app.pendingLClick = false;
                ReleaseCapture();
                HandleViewportPartLeftClick(x, y);
            } else {
                FinishNavInteraction();
            }
            return 0;
        }
        case WM_RBUTTONUP: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            if (g_app.pendingRClick) {
                g_app.pendingRClick = false;
                ReleaseCapture();
                HandleViewportPartRightClick(x, y);
            } else {
                FinishNavInteraction();
            }
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT && g_app.measureMode && g_app.navMode == NavMode::None) {
                SetCursor(LoadCursor(nullptr, IDC_CROSS));
                return TRUE;
            }
            break;
        }
        case WM_MOUSELEAVE: {
            if (g_app.measureMode) {
                ClearMeasureHoverVisual(true);
            }
            return 0;
        }
        case WM_CAPTURECHANGED: {
            g_app.pendingLClick = false;
            g_app.pendingRClick = false;
            g_app.pendingMClick = false;
            if (g_app.navMode != NavMode::None) {
                g_app.navMode = NavMode::None;
                ScheduleRecomposite(80);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);

            // Promote click to drag once pointer moves beyond 4px threshold
            if (g_app.pendingLClick && (std::abs(x - g_app.downX) > 4 || std::abs(y - g_app.downY) > 4)) {
                g_app.pendingLClick = false;
                StartNavInteraction(NavMode::Rotate, g_app.downX, g_app.downY);
            } else if (g_app.pendingRClick && (std::abs(x - g_app.downX) > 4 || std::abs(y - g_app.downY) > 4)) {
                g_app.pendingRClick = false;
                StartNavInteraction(NavMode::Pan, g_app.downX, g_app.downY);
            } else if (g_app.pendingMClick && (std::abs(x - g_app.downX) > 4 || std::abs(y - g_app.downY) > 4)) {
                g_app.pendingMClick = false;
                HandleMiddleDown(g_app.downX, g_app.downY);
            }

            if (g_app.navMode == NavMode::None && !g_app.pendingLClick && !g_app.pendingRClick && !g_app.pendingMClick) {
                if (g_app.measureMode) {
                    TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                    TrackMouseEvent(&tme);
                    HandleMeasureViewportHover(x, y);
                }
                return 0;
            }

            int dx = x - g_app.lastX;
            int dy = y - g_app.lastY;
            SafeInvoke([&]() {
                if (g_app.navMode == NavMode::Rotate) {
                    OrbitCameraAroundPivot(dx, dy);
                    g_app.lastX = x;
                    g_app.lastY = y;
                } else if (g_app.navMode == NavMode::Pan && !g_app.view.IsNull()) {
                    g_app.view->Pan(dx, -dy);
                    g_app.lastX = x;
                    g_app.lastY = y;
                } else if (g_app.navMode == NavMode::Zoom && !g_app.view.IsNull()) {
                    if (dy != 0) {
                        g_app.view->ZoomAtPoint(0, 0, 0, -dy);
                        g_app.view->Redraw();
                        g_app.lastX = x;
                        g_app.lastY = y;
                    }
                }
            });
            return 0;
        }
        case WM_MOUSEWHEEL: {
            POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(hwnd, &pt);
            HandleViewMouseWheel(wParam, pt.x, pt.y);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// -----------------------------------------------------------------------------
// Dynamic Multi-Pane Window Layout (Sidebar | TopBar [+ MeasureBar] + 3D View | Parts)
// -----------------------------------------------------------------------------

void LayoutMainChildWindows() {
    if (!g_app.hwndMain) return;
    RECT rc;
    GetClientRect(g_app.hwndMain, &rc);
    const int totalW = static_cast<int>(rc.right);
    const int totalH = static_cast<int>(rc.bottom);
    if (totalW <= 120 || totalH <= 120) return; // Ignore minimized / degenerate sizes

    // Responsive auto-scaling: adapts cleanly to every user's monitor size, aspect ratio, DPI,
    // and fullscreen/maximized state while keeping the 3D viewport spacious and comfortable!
    g_app.baseDpiScale = QueryWindowDpiScale(g_app.hwndMain);
    const float logicalW = static_cast<float>(totalW) / g_app.baseDpiScale;
    const float logicalH = static_cast<float>(totalH) / g_app.baseDpiScale;
    const float adaptive = std::clamp(std::min(logicalW / 1400.0f, logicalH / 840.0f), 0.84f, 1.85f);
    const float maxScaleForWidth = (static_cast<float>(totalW) * 0.54f) / (328.0f + 292.0f);
    const float newScale = std::clamp(std::min(g_app.baseDpiScale * adaptive, maxScaleForWidth), 0.80f, 2.80f);

    if (std::fabs(newScale - g_app.dpiScale) > 0.005f) {
        if (g_app.hwndInlineEdit) CloseInlinePxEditor(true);
        if (g_app.hInlineEditFont) {
            DeleteObject(g_app.hInlineEditFont);
            g_app.hInlineEditFont = nullptr;
        }
        g_app.dpiScale = newScale;
    }

    g_app.panelWidth = Si(328.0f);
    g_app.topBarHeight = Si(46.0f);
    g_app.measureBarHeight = Si(42.0f);
    g_app.sectionBarHeight = Si(42.0f);
    g_app.partsPanelWidth = Si(std::clamp(g_app.partsPanelLogicalW, 220.0f, 520.0f));

    const int leftW = g_app.panelWidth;
    const int topH = g_app.topBarHeight;
    const int measureH = g_app.measureMode ? g_app.measureBarHeight : 0;
    const int sectionH = g_app.sectionMode ? g_app.sectionBarHeight : 0;
    const int viewTop = topH + measureH + sectionH;
    const int rightAreaW = std::max(1, totalW - leftW);
    const int partsW = (g_app.showPartsPanel && rightAreaW > Si(380.0f)) ? g_app.partsPanelWidth : 0;
    const int viewW = std::max(1, rightAreaW - partsW);
    const int viewH = std::max(1, totalH - viewTop);

    if (g_app.hwndPanel) {
        MoveWindow(g_app.hwndPanel, 0, 0, leftW, totalH, TRUE);
        InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
    }
    if (g_app.hwndTopBar) {
        MoveWindow(g_app.hwndTopBar, leftW, 0, rightAreaW, topH, TRUE);
        InvalidateRect(g_app.hwndTopBar, nullptr, FALSE);
    }
    if (g_app.hwndMeasureBar) {
        if (measureH > 0) {
            MoveWindow(g_app.hwndMeasureBar, leftW, topH, rightAreaW, measureH, TRUE);
            ShowWindow(g_app.hwndMeasureBar, SW_SHOW);
            InvalidateRect(g_app.hwndMeasureBar, nullptr, FALSE);
        } else {
            ShowWindow(g_app.hwndMeasureBar, SW_HIDE);
        }
    }
    if (g_app.hwndSectionBar) {
        if (sectionH > 0) {
            MoveWindow(g_app.hwndSectionBar, leftW, topH + measureH, rightAreaW, sectionH, TRUE);
            ShowWindow(g_app.hwndSectionBar, SW_SHOW);
            InvalidateRect(g_app.hwndSectionBar, nullptr, FALSE);
        } else {
            ShowWindow(g_app.hwndSectionBar, SW_HIDE);
        }
    }
    if (g_app.hwndViewGL) {
        MoveWindow(g_app.hwndViewGL, leftW, viewTop, viewW, viewH, TRUE);
    }
    if (g_app.hwndViewComp) {
        MoveWindow(g_app.hwndViewComp, leftW, viewTop, viewW, viewH, TRUE);
    }
    if (g_app.hwndBgBar) {
        const int bgW = Si(242.0f);
        const int bgH = Si(38.0f);
        if (viewW >= bgW + Si(20.0f) && viewH >= bgH + Si(16.0f)) {
            MoveWindow(g_app.hwndBgBar, leftW + Si(10.0f), viewTop + Si(8.0f), bgW, bgH, TRUE);
            HRGN rgn = CreateRoundRectRgn(0, 0, bgW + 1, bgH + 1, bgH, bgH);
            SetWindowRgn(g_app.hwndBgBar, rgn, TRUE);
            SetWindowPos(g_app.hwndBgBar, HWND_TOP, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOACTIVATE);
            InvalidateRect(g_app.hwndBgBar, nullptr, FALSE);
        } else {
            ShowWindow(g_app.hwndBgBar, SW_HIDE);
        }
    }
    if (g_app.hwndMeasureCard) {
        const bool showEnvRow = (g_app.measureShowBBox && g_app.measureHasBBox);
        const int mcW = std::min(Si(474.0f), std::max(Si(284.0f), viewW - Si(20.0f)));
        const int mcH = showEnvRow ? Si(86.0f) : Si(60.0f);
        if (g_app.measureMode && viewW >= Si(300.0f) && viewH >= mcH + Si(72.0f)) {
            MoveWindow(g_app.hwndMeasureCard, leftW + Si(10.0f), viewTop + viewH - mcH - Si(10.0f), mcW, mcH, TRUE);
            const int rPx = Si(31.0f);
            HRGN rgn = CreateRoundRectRgn(0, 0, mcW + 1, mcH + 1, rPx, rPx);
            SetWindowRgn(g_app.hwndMeasureCard, rgn, TRUE);
            SetWindowPos(g_app.hwndMeasureCard, HWND_TOP, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOACTIVATE);
            InvalidateRect(g_app.hwndMeasureCard, nullptr, FALSE);
        } else {
            ShowWindow(g_app.hwndMeasureCard, SW_HIDE);
        }
    }
    if (g_app.quickBarVisible) {
        PositionQuickBar();
    }
    if (g_app.hwndPartsPanel) {
        if (partsW > 0) {
            MoveWindow(g_app.hwndPartsPanel, leftW + viewW, viewTop, partsW, viewH, TRUE);
            ShowWindow(g_app.hwndPartsPanel, SW_SHOW);
            InvalidateRect(g_app.hwndPartsPanel, nullptr, FALSE);
        } else {
            ShowWindow(g_app.hwndPartsPanel, SW_HIDE);
        }
    }
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_DROPFILES: {
            HDROP hDrop = reinterpret_cast<HDROP>(wParam);
            UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
            if (count > 0) {
                UINT len = DragQueryFileW(hDrop, 0, nullptr, 0);
                std::wstring path(len, L'\0');
                DragQueryFileW(hDrop, 0, &path[0], len + 1);
                LoadStepAsync(path);
            }
            DragFinish(hDrop);
            return 0;
        }
        case WM_TIMER: {
            if (wParam == TIMER_LOAD_TICK) {
                if (!g_app.isLoading.load()) {
                    KillTimer(hwnd, TIMER_LOAD_TICK);
                    return 0;
                }
                ++g_app.loadAnimTick;
                double sec = std::chrono::duration<double>(
                    std::chrono::steady_clock::now() - g_app.loadStartTime).count();
                std::wstring stage;
                {
                    std::lock_guard<std::mutex> lock(g_app.progressMutex);
                    stage = g_app.loadingStageText;
                }
                std::wostringstream oss;
                oss << L"載入中 · " << stage << L" ("
                    << std::fixed << std::setprecision(1) << sec << L"s)";
                SetStatusBadge(true, oss.str(), false);
                if (g_app.hwndPanel) InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
                return 0;
            }
            if (wParam == TIMER_VEC_EXPORT_TICK) {
                if (!g_app.isExportingVector.load()) {
                    KillTimer(hwnd, TIMER_VEC_EXPORT_TICK);
                    return 0;
                }
                ++g_app.loadAnimTick;
                double sec = std::chrono::duration<double>(
                    std::chrono::steady_clock::now() - g_app.vecExportStartTime).count();
                std::wstring fmtLbl, stage;
                {
                    std::lock_guard<std::mutex> lock(g_app.vecExportMutex);
                    fmtLbl = g_app.vecExportFmtLabel;
                    stage = g_app.vecExportStageText;
                }
                std::wostringstream oss;
                if (g_app.cancelVectorExport.load(std::memory_order_relaxed)) {
                    oss << L"正在取消 " << fmtLbl << L" 向量匯出...";
                } else {
                    oss << L"匯出 " << fmtLbl << L" · " << stage << L" ("
                        << std::fixed << std::setprecision(1) << sec << L"s)";
                }
                SetStatusBadge(true, oss.str(), false);
                if (g_app.hwndPanel) InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
                return 0;
            }
            if (wParam == TIMER_COPY_FEEDBACK) {
                KillTimer(hwnd, TIMER_COPY_FEEDBACK);
                g_app.copyFeedbackActive = false;
                RepaintTopBarNow();
                return 0;
            }
            break;
        }
        case WM_STEP_LOADED: {
            KillTimer(hwnd, TIMER_LOAD_TICK);
            auto* res = reinterpret_cast<LoadedStepResult*>(wParam);
            if (res) {
                g_app.isMeshOnlyModel = res->isMeshOnly;
                std::wostringstream oss;
                oss << L"模型：" << res->fileName << L" ("
                    << std::fixed << std::setprecision(1) << res->elapsedSec << L"s)\n"
                    << L"尺寸：" << std::setprecision(1)
                    << res->sizeX << L" × " << res->sizeY << L" × " << res->sizeZ;
                if (!res->parts.empty()) {
                    oss << L"｜" << res->parts.size() << L" 個零件";
                }
                if (!res->colors.empty()) {
                    oss << L"｜含 " << res->colors.size() << L" 組上色";
                }
                oss << L"\nCtrl+Z/Y 復原重做｜中鍵旋轉｜支援 STEP/IGES/STL/3MF";
                DisplayShape(res->shape, res->colors, res->parts, res->treeNodes, res->center, oss.str());
                delete res;
            }
            return 0;
        }
        case WM_STEP_FAILED: {
            KillTimer(hwnd, TIMER_LOAD_TICK);
            auto* errPtr = reinterpret_cast<std::wstring*>(wParam);
            std::wstring errMsg = errPtr ? *errPtr : L"無法讀取此 3D 檔案。";
            delete errPtr;
            SetStatusBadge(false, L"載入失敗", true);
            ShowThemedNoticeDialog(hwnd, L"ID LineViewer OCCT", L"3D 檔案載入失敗", errMsg, true);
            return 0;
        }
        case WM_VECTOR_EXPORT_DONE: {
            KillTimer(hwnd, TIMER_VEC_EXPORT_TICK);
            auto* done = reinterpret_cast<VectorExportDoneResult*>(wParam);
            if (done) {
                const wchar_t* fmtName =
                    (done->fmt == idlv::VectorExportFormat::SVG) ? L"SVG" :
                    (done->fmt == idlv::VectorExportFormat::PDF) ? L"PDF" : L"DXF";
                if (done->canceled) {
                    SetStatusBadge(false, std::wstring(L"已取消 ") + fmtName + L" 向量匯出", true);
                } else if (done->ok) {
                    std::wstring fname = std::filesystem::path(done->filePath).filename().wstring();
                    std::wostringstream badge;
                    badge << L"已匯出 " << fmtName << L"｜" << done->segCount << L" 線段";
                    SetStatusBadge(false, badge.str(), true);

                    std::wostringstream msg;
                    msg << L"檔案：" << fname << L"\n"
                        << L"格式：" << fmtName << L" 真向量線稿（連續曲線縫合＋雙圖層）\n"
                        << L"線段數：" << done->segCount << L" 段｜耗時 "
                        << std::fixed << std::setprecision(2) << done->elapsedSec << L" 秒\n\n"
                        << L"可直接匯入 Illustrator / Figma / AutoCAD / Creo 編輯！";
                    ShowThemedNoticeDialog(hwnd, L"ID LineViewer OCCT",
                                           std::wstring(fmtName) + L" 向量線稿匯出成功", msg.str(), false);
                } else {
                    SetStatusBadge(false, L"向量匯出失敗", true);
                    ShowThemedNoticeDialog(hwnd, L"ID LineViewer OCCT",
                                           std::wstring(fmtName) + L" 向量線稿匯出失敗",
                                           done->errorMsg.empty() ? L"無法產生向量線稿。" : done->errorMsg,
                                           true);
                }
                delete done;
            }
            return 0;
        }
        case WM_DPICHANGED: {
            const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
            if (suggested) {
                SetWindowPos(hwnd, nullptr,
                             suggested->left, suggested->top,
                             suggested->right - suggested->left,
                             suggested->bottom - suggested->top,
                             SWP_NOZORDER | SWP_NOACTIVATE);
            }
            LayoutMainChildWindows();
            return 0;
        }
        case WM_SIZE: {
            LayoutMainChildWindows();
            return 0;
        }
        case WM_DESTROY: {
            g_app.cancelVectorExport = true;
            idlv::UserPreferences prefs;
            prefs.lineArtMode        = g_app.lineArtMode;
            prefs.outerWidth         = g_app.outerWidth;
            prefs.innerWidth         = g_app.innerWidth;
            prefs.outerStyle         = static_cast<int>(g_app.outerStyle);
            prefs.showStepColors     = g_app.showStepColors;
            prefs.enableShading      = g_app.enableShading;
            prefs.usePerspective     = g_app.usePerspective;
            prefs.bgPreset           = static_cast<int>(g_app.bgPreset);
            prefs.transparentExport  = g_app.transparentExport;
            prefs.pureLineArtExport  = g_app.pureLineArtExport;
            prefs.showPartsPanel     = g_app.showPartsPanel;
            prefs.partsPanelLogicalW = static_cast<int>(std::lround(std::clamp(g_app.partsPanelLogicalW, 220.0f, 520.0f)));

            WINDOWPLACEMENT wp = {};
            wp.length = sizeof(wp);
            if (GetWindowPlacement(hwnd, &wp)) {
                const RECT& nr = wp.rcNormalPosition;
                const int nw = static_cast<int>(nr.right - nr.left);
                const int nh = static_cast<int>(nr.bottom - nr.top);
                if (nw >= 640 && nh >= 420) {
                    prefs.hasWindowRect = true;
                    prefs.winX = static_cast<int>(nr.left);
                    prefs.winY = static_cast<int>(nr.top);
                    prefs.winW = nw;
                    prefs.winH = nh;
                }
                prefs.winMaximized = (wp.showCmd == SW_SHOWMAXIMIZED);
            }
            idlv::SaveUserPreferences(prefs);

            g_app.isClosing = true;
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    SetUnhandledExceptionFilter(AppUnhandledExceptionFilter);
    EnablePerMonitorDpiAwareness();
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    Gdiplus::GdiplusStartupInput gdipIn;
    Gdiplus::GdiplusStartup(&g_app.gdiplusToken, &gdipIn, nullptr);
    LoadEmbeddedCatSprite();

    // Restore persisted user preferences & window layout
    idlv::UserPreferences savedPrefs;
    const bool hasSavedPrefs = idlv::LoadUserPreferences(savedPrefs);
    if (hasSavedPrefs) {
        g_app.lineArtMode        = savedPrefs.lineArtMode;
        g_app.outerWidth         = std::clamp(savedPrefs.outerWidth, 0.0f, 12.0f);
        g_app.innerWidth         = std::clamp(savedPrefs.innerWidth, 0.0f, 5.0f);
        g_app.outerStyle         = static_cast<OuterLineStyle>(std::clamp(savedPrefs.outerStyle, 0, 3));
        g_app.showStepColors     = savedPrefs.showStepColors;
        g_app.enableShading      = savedPrefs.enableShading;
        g_app.usePerspective     = savedPrefs.usePerspective;
        g_app.bgPreset           = static_cast<ViewportBgPreset>(std::clamp(savedPrefs.bgPreset, 0, kViewportBgCount - 1));
        g_app.transparentExport  = savedPrefs.transparentExport;
        g_app.pureLineArtExport  = savedPrefs.pureLineArtExport;
        g_app.showPartsPanel     = savedPrefs.showPartsPanel;
        g_app.partsPanelLogicalW = static_cast<float>(std::clamp(savedPrefs.partsPanelLogicalW, 220, 520));
    }
    g_app.fileAssocEnabled = idlv::IsFileAssocRegistered();

    g_app.baseDpiScale = QuerySystemDpiScale();
    g_app.dpiScale = g_app.baseDpiScale;
    g_app.panelWidth = Si(328.0f);
    g_app.topBarHeight = Si(46.0f);
    g_app.measureBarHeight = Si(42.0f);
    g_app.partsPanelWidth = Si(g_app.partsPanelLogicalW);

    HICON hIconBig = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
    HICON hIconSmall = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(101), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));

    WNDCLASSEXW wcMain = {};
    wcMain.cbSize = sizeof(WNDCLASSEXW);
    wcMain.lpfnWndProc = MainWndProc;
    wcMain.hInstance = hInstance;
    wcMain.lpszClassName = L"IDLineViewerMain";
    wcMain.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcMain.hIcon = hIconBig;
    wcMain.hIconSm = hIconSmall;
    RegisterClassExW(&wcMain);

    WNDCLASSW wcPanel = {};
    wcPanel.lpfnWndProc = PanelWndProc;
    wcPanel.hInstance = hInstance;
    wcPanel.lpszClassName = L"IDLineViewerPanel";
    wcPanel.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcPanel);

    WNDCLASSW wcTopBar = {};
    wcTopBar.lpfnWndProc = TopBarWndProc;
    wcTopBar.hInstance = hInstance;
    wcTopBar.lpszClassName = L"IDLineViewerTopBar";
    wcTopBar.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcTopBar);

    WNDCLASSW wcMeasureBar = {};
    wcMeasureBar.lpfnWndProc = MeasureBarWndProc;
    wcMeasureBar.hInstance = hInstance;
    wcMeasureBar.lpszClassName = L"IDLineViewerMeasureBar";
    wcMeasureBar.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcMeasureBar);

    WNDCLASSW wcParts = {};
    wcParts.style = CS_DBLCLKS;
    wcParts.lpfnWndProc = PartsPanelWndProc;
    wcParts.hInstance = hInstance;
    wcParts.lpszClassName = L"IDLineViewerPartsPanel";
    wcParts.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcParts);

    WNDCLASSW wcViewGL = {};
    wcViewGL.lpfnWndProc = ViewGLWndProc;
    wcViewGL.hInstance = hInstance;
    wcViewGL.lpszClassName = L"IDLineViewerOCCTView";
    wcViewGL.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcViewGL);

    WNDCLASSW wcViewComp = {};
    wcViewComp.lpfnWndProc = CompositeWndProc;
    wcViewComp.hInstance = hInstance;
    wcViewComp.lpszClassName = L"IDLineViewerCompositeView";
    wcViewComp.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcViewComp);

    WNDCLASSW wcBgBar = {};
    wcBgBar.lpfnWndProc = BgBarWndProc;
    wcBgBar.hInstance = hInstance;
    wcBgBar.lpszClassName = L"IDLineViewerBgBar";
    wcBgBar.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcBgBar);

    WNDCLASSW wcQuickBar = {};
    wcQuickBar.lpfnWndProc = QuickBarWndProc;
    wcQuickBar.hInstance = hInstance;
    wcQuickBar.lpszClassName = L"IDLineViewerQuickBar";
    wcQuickBar.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcQuickBar);

    WNDCLASSW wcMeasureCard = {};
    wcMeasureCard.lpfnWndProc = MeasureCardWndProc;
    wcMeasureCard.hInstance = hInstance;
    wcMeasureCard.lpszClassName = L"IDLineViewerMeasureCard";
    wcMeasureCard.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcMeasureCard);

    WNDCLASSW wcSectionBar = {};
    wcSectionBar.lpfnWndProc = SectionBarWndProc;
    wcSectionBar.hInstance = hInstance;
    wcSectionBar.lpszClassName = L"IDLineViewerSectionBar";
    wcSectionBar.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcSectionBar);

    // Automatically adapt initial window dimensions OR safely restore last window rect (multi-monitor clamped!)
    RECT wa = {0, 0, 1440, 900};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    const int waW = std::max(800, static_cast<int>(wa.right - wa.left));
    const int waH = std::max(600, static_cast<int>(wa.bottom - wa.top));
    int winW = std::min(waW - 32, std::max(Si(1320.0f), static_cast<int>(std::lround(waW * 0.82))));
    int winH = std::min(waH - 32, std::max(Si(800.0f),  static_cast<int>(std::lround(waH * 0.84))));
    int startX = wa.left + std::max(0, (waW - winW) / 2);
    int startY = wa.top + std::max(0, (waH - winH) / 2);

    if (hasSavedPrefs && savedPrefs.hasWindowRect) {
        RECT req = {savedPrefs.winX, savedPrefs.winY,
                    savedPrefs.winX + savedPrefs.winW, savedPrefs.winY + savedPrefs.winH};
        HMONITOR hMon = MonitorFromRect(&req, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        RECT monWa = wa;
        if (hMon && GetMonitorInfoW(hMon, &mi)) {
            monWa = mi.rcWork;
        }
        const int mW = std::max(640, static_cast<int>(monWa.right - monWa.left));
        const int mH = std::max(420, static_cast<int>(monWa.bottom - monWa.top));
        winW = std::clamp(savedPrefs.winW, 640, mW);
        winH = std::clamp(savedPrefs.winH, 420, mH);
        startX = std::clamp(savedPrefs.winX, static_cast<int>(monWa.left), static_cast<int>(monWa.right) - winW);
        startY = std::clamp(savedPrefs.winY, static_cast<int>(monWa.top), static_cast<int>(monWa.bottom) - winH);
    }

    g_app.hwndMain = CreateWindowExW(
        0, L"IDLineViewerMain", L"ID LineViewer · 3D 線稿檢視器 (OpenCASCADE)",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        startX, startY, winW, winH,
        nullptr, nullptr, hInstance, nullptr);

    ApplyThemedTitleBar(g_app.hwndMain);
    DragAcceptFiles(g_app.hwndMain, TRUE);

    g_app.hwndPanel = CreateWindowExW(
        0, L"IDLineViewerPanel", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
        0, 0, g_app.panelWidth, 600,
        g_app.hwndMain, nullptr, hInstance, nullptr);

    g_app.hwndTopBar = CreateWindowExW(
        0, L"IDLineViewerTopBar", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        g_app.panelWidth, 0, 600, g_app.topBarHeight,
        g_app.hwndMain, nullptr, hInstance, nullptr);

    g_app.hwndMeasureBar = CreateWindowExW(
        0, L"IDLineViewerMeasureBar", L"",
        WS_CHILD | WS_CLIPSIBLINGS,
        g_app.panelWidth, g_app.topBarHeight, 600, g_app.measureBarHeight,
        g_app.hwndMain, nullptr, hInstance, nullptr);

    g_app.hwndSectionBar = CreateWindowExW(
        0, L"IDLineViewerSectionBar", L"",
        WS_CHILD | WS_CLIPSIBLINGS,
        g_app.panelWidth, g_app.topBarHeight, 600, g_app.sectionBarHeight,
        g_app.hwndMain, nullptr, hInstance, nullptr);

    g_app.hwndPartsPanel = CreateWindowExW(
        0, L"IDLineViewerPartsPanel", L"",
        WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
        0, 0, g_app.partsPanelWidth, 600,
        g_app.hwndMain, nullptr, hInstance, nullptr);

    // Native live search input inside Model Tree drawer
    g_app.hPartsSearchBg = CreateSolidBrush(RGB(255, 255, 255));
    g_app.hwndPartsSearch = CreateWindowExW(
        0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        Si(34.0f), Si(76.0f), Si(200.0f), Si(18.0f),
        g_app.hwndPartsPanel, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_PARTS_SEARCH_EDIT)),
        hInstance, nullptr);
    if (g_app.hwndPartsSearch) {
        g_app.hPartsSearchFont = CreateFontW(
            -Si(12.0f), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei");
        SendMessageW(g_app.hwndPartsSearch, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.hPartsSearchFont), TRUE);
        SendMessageW(g_app.hwndPartsSearch, EM_LIMITTEXT, 80, 0);
        g_app.origPartsSearchProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(g_app.hwndPartsSearch, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(PartsSearchEditProc)));
    }

    g_app.hwndViewGL = CreateWindowExW(
        0, L"IDLineViewerOCCTView", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        g_app.panelWidth, g_app.topBarHeight, 600, 600,
        g_app.hwndMain, nullptr, hInstance, nullptr);

    g_app.hwndViewComp = CreateWindowExW(
        0, L"IDLineViewerCompositeView", L"",
        WS_CHILD | WS_CLIPSIBLINGS,
        g_app.panelWidth, g_app.topBarHeight, 600, 600,
        g_app.hwndMain, nullptr, hInstance, nullptr);
    SetWindowPos(g_app.hwndViewComp, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

    g_app.hwndBgBar = CreateWindowExW(
        0, L"IDLineViewerBgBar", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        g_app.panelWidth + Si(12.0f), g_app.topBarHeight + Si(10.0f), Si(236.0f), Si(34.0f),
        g_app.hwndMain, nullptr, hInstance, nullptr);
    SetWindowPos(g_app.hwndBgBar, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

    g_app.hwndQuickBar = CreateWindowExW(
        0, L"IDLineViewerQuickBar", L"",
        WS_CHILD | WS_CLIPSIBLINGS,
        g_app.panelWidth + Si(40.0f), g_app.topBarHeight + Si(40.0f), Si(320.0f), Si(38.0f),
        g_app.hwndMain, nullptr, hInstance, nullptr);

    g_app.hwndMeasureCard = CreateWindowExW(
        0, L"IDLineViewerMeasureCard", L"",
        WS_CHILD | WS_CLIPSIBLINGS,
        g_app.panelWidth + Si(14.0f), g_app.topBarHeight + Si(100.0f), Si(350.0f), Si(94.0f),
        g_app.hwndMain, nullptr, hInstance, nullptr);

    LayoutMainChildWindows();

    // Initialize OpenCASCADE OpenGL Engine + Soft Studio Lights + Depth/Normal Shader
    std::wstring initErr;
    bool initOk = SafeInvoke([&]() {
        g_app.displayConn = new Aspect_DisplayConnection();
        g_app.graphicDriver = new OpenGl_GraphicDriver(g_app.displayConn);
        g_app.viewer = new V3d_Viewer(g_app.graphicDriver);
        SetupSoftStudioLights();

        g_app.context = new AIS_InteractiveContext(g_app.viewer);
        if (!g_app.context->DefaultDrawer().IsNull() && !g_app.context->DefaultDrawer()->ShadingAspect().IsNull()) {
            Quantity_Color whiteSurf(kCanvasR / 255.0, kCanvasG / 255.0, kCanvasB / 255.0, Quantity_TOC_RGB);
            ConfigureAspectSurface(g_app.context->DefaultDrawer()->ShadingAspect()->Aspect(), whiteSurf, false);
        }
        g_app.view = g_app.viewer->CreateView();
        g_app.depthNormalShader = CreateDepthNormalShader();

        Handle(WNT_Window) wntWin = new WNT_Window(g_app.hwndViewGL);
        g_app.view->SetWindow(wntWin);
        if (!wntWin->IsMapped()) wntWin->Map();

        ApplyViewportBackground(false);
        g_app.view->SetShadingModel(
            g_app.enableShading ? Graphic3d_TypeOfShadingModel_Phong : Graphic3d_TypeOfShadingModel_Unlit);
        if (!g_app.view->Camera().IsNull()) {
            g_app.view->Camera()->SetProjectionType(
                g_app.usePerspective
                    ? Graphic3d_Camera::Projection_Perspective
                    : Graphic3d_Camera::Projection_Orthographic);
        }

        auto& rParams = g_app.view->ChangeRenderingParams();
        rParams.NbMsaaSamples = 4;
        rParams.LineFeather = 1.25f;
        g_app.view->MustBeResized();
    }, &initErr);

    const int showCmd = (hasSavedPrefs && savedPrefs.winMaximized) ? SW_SHOWMAXIMIZED : nCmdShow;
    ShowWindow(g_app.hwndMain, showCmd);
    UpdateWindow(g_app.hwndMain);

    if (!initOk) {
        MessageBoxW(g_app.hwndMain, (L"3D 繪圖引擎初始化失敗：\n" + initErr).c_str(),
                    L"ID LineViewer OCCT", MB_OK | MB_ICONERROR);
    } else {
        gp_Pnt demoCenter;
        std::vector<ShapeColorPair> demoColors;
        std::vector<PartEntry> demoParts;
        std::vector<TreeNode> demoTree;
        TopoDS_Shape demo = BuildDefaultDemoShape(demoCenter, demoColors, demoParts, demoTree);
        DisplayShape(demo, demoColors, demoParts, demoTree, demoCenter,
                     L"模型：貓咪頭範例（支援 STEP / IGES / STL / 3MF）\n"
                     L"Ctrl+Z / Ctrl+Y 復原｜SVG/PDF/DXF 向量匯出\n"
                     L"中鍵旋轉｜Shift+中鍵平移｜滾輪縮放");

        // Auto-open 3D file if dropped onto ID_LineViewer.exe or double-clicked via file association
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (argv) {
            if (argc >= 2 && argv[1] && argv[1][0] != L'\0') {
                std::error_code ec;
                if (std::filesystem::exists(std::filesystem::path(argv[1]), ec)) {
                    LoadStepAsync(argv[1]);
                }
            }
            LocalFree(argv);
        }
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        const HWND hFocus = GetFocus();
        const bool editingPx = (g_app.hwndInlineEdit != nullptr && hFocus == g_app.hwndInlineEdit);
        const bool editingSearch = (g_app.hwndPartsSearch != nullptr && hFocus == g_app.hwndPartsSearch);
        const bool editingText = editingPx || editingSearch;
        if (!editingText && msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            if (g_app.measureMode) {
                ExitMeasureMode(true);
            } else {
                HideQuickBar();
                if (!g_app.selectedParts.empty()) {
                    ClearSelectedParts();
                    RepaintPartsPanelNow();
                    RecompositeFromCache(L"已取消選取零件");
                }
            }
            continue;
        }
        if (!editingText && msg.message == WM_KEYDOWN && msg.wParam == 'Z' &&
            (GetKeyState(VK_CONTROL) < 0) && (GetKeyState(VK_MENU) >= 0)) {
            if (GetKeyState(VK_SHIFT) < 0) {
                RedoHistory();
            } else {
                UndoHistory();
            }
            continue;
        }
        if (!editingText && msg.message == WM_KEYDOWN && msg.wParam == 'Y' &&
            (GetKeyState(VK_CONTROL) < 0) && (GetKeyState(VK_MENU) >= 0)) {
            RedoHistory();
            continue;
        }
        if (!editingText && msg.message == WM_KEYDOWN && msg.wParam == 'F' &&
            (GetKeyState(VK_CONTROL) >= 0) && (GetKeyState(VK_MENU) >= 0)) {
            if (!g_app.isLoading.load()) {
                SafeInvoke([&]() { ResetAndFitView(); });
            }
            continue;
        }
        if (!editingText && msg.message == WM_KEYDOWN && msg.wParam == 'C' &&
            (GetKeyState(VK_CONTROL) < 0) && (GetKeyState(VK_MENU) >= 0)) {
            CopyMode cm = g_app.pureLineArtExport
                              ? CopyMode::PureLineArt
                              : (g_app.transparentExport ? CopyMode::TransparentPng : CopyMode::Current);
            CopyCurrentViewToClipboard(cm);
            continue;
        }
        if (msg.message == WM_MOUSEWHEEL) {
            POINT pt = {GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam)};
            RECT panelRc, partsRc, secRc, viewRc;
            if (g_app.sectionMode && g_app.hwndSectionBar &&
                GetWindowRect(g_app.hwndSectionBar, &secRc) && PtInRect(&secRc, pt)) {
                HandleSectionBarMouseWheel(msg.wParam);
                continue;
            }
            if (g_app.hwndPanel && GetWindowRect(g_app.hwndPanel, &panelRc) && PtInRect(&panelRc, pt)) {
                HandlePanelMouseWheel(msg.wParam);
                continue;
            }
            if (g_app.showPartsPanel && g_app.hwndPartsPanel &&
                GetWindowRect(g_app.hwndPartsPanel, &partsRc) && PtInRect(&partsRc, pt)) {
                HandlePartsMouseWheel(msg.wParam);
                continue;
            }
            if (g_app.hwndViewGL && GetWindowRect(g_app.hwndViewGL, &viewRc) && PtInRect(&viewRc, pt)) {
                ScreenToClient(g_app.hwndViewGL, &pt);
                SafeInvoke([&]() { HandleViewMouseWheel(msg.wParam, pt.x, pt.y); });
                continue;
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_app.hInlineEditFont) { DeleteObject(g_app.hInlineEditFont); g_app.hInlineEditFont = nullptr; }
    if (g_app.hInlineEditBg) { DeleteObject(g_app.hInlineEditBg); g_app.hInlineEditBg = nullptr; }
    if (g_app.hPartsSearchFont) { DeleteObject(g_app.hPartsSearchFont); g_app.hPartsSearchFont = nullptr; }
    if (g_app.hPartsSearchBg) { DeleteObject(g_app.hPartsSearchBg); g_app.hPartsSearchBg = nullptr; }
    FreeEmbeddedCatSprite();
    if (g_app.gdiplusToken) {
        Gdiplus::GdiplusShutdown(g_app.gdiplusToken);
    }
    CoUninitialize();
    return 0;
}
