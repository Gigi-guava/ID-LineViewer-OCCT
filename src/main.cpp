#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>
#include <objbase.h>
#include <objidl.h>
#include <wincodec.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>
#include <vector>

namespace Gdiplus {
using std::max;
using std::min;
} // namespace Gdiplus
#include <gdiplus.h>

#include "cat_sprite.h"

// OpenCASCADE Core, Modeling, STEP & Visualization Headers
#include <AIS_InteractiveContext.hxx>
#include <AIS_Shape.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <Aspect_PolygonOffsetMode.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBndLib.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <Bnd_Box.hxx>
#include <GeomAbs_Shape.hxx>
#include <Graphic3d_AspectFillArea3d.hxx>
#include <Graphic3d_BufferType.hxx>
#include <Graphic3d_Camera.hxx>
#include <Graphic3d_MaterialAspect.hxx>
#include <Graphic3d_RenderingParams.hxx>
#include <Graphic3d_TypeOfBackfacingModel.hxx>
#include <Graphic3d_TypeOfShadingModel.hxx>
#include <Image_Format.hxx>
#include <Image_PixMap.hxx>
#include <Message_ProgressIndicator.hxx>
#include <Message_ProgressRange.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <Prs3d_Drawer.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Prs3d_ShadingAspect.hxx>
#include <Quantity_Color.hxx>
#include <STEPControl_Reader.hxx>
#include <SelectMgr_ViewerSelector.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <V3d_ImageDumpOptions.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>
#include <WNT_Window.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>

#define WM_STEP_LOADED       (WM_USER + 100)
#define WM_STEP_FAILED       (WM_USER + 101)

#define TIMER_RECOMPOSITE    2001
#define TIMER_LOAD_TICK      2002

// Pure crisp white 3D canvas for clean ID line-art
static constexpr uint8_t kCanvasR = 255;
static constexpr uint8_t kCanvasG = 255;
static constexpr uint8_t kCanvasB = 255;

// Warm Orange + Cream Palette (BeetBuh inspired)
static const Gdiplus::Color kColSidebarBg(255, 250, 243, 232);   // #FAF3E8 淡黃暖米底
static const Gdiplus::Color kColCardBg(255, 255, 251, 245);      // #FFFBF5 奶油白卡片
static const Gdiplus::Color kColCardBorder(255, 232, 214, 194);  // #E8D6C2 溫潤邊框
static const Gdiplus::Color kColFooterBg(255, 243, 231, 215);    // #F3E7D7 淺杏資訊底
static const Gdiplus::Color kColOrange(255, 242, 92, 25);        // #F25C19 活力設計橘
static const Gdiplus::Color kColOrangeHover(255, 217, 75, 15);   // #D94B0F 深橘懸停
static const Gdiplus::Color kColOrangeSoft(255, 253, 228, 210);  // #FDE4D2 淡橘徽章底
static const Gdiplus::Color kColOrangeText(255, 198, 60, 8);     // #C63C08 深橘數值字
static const Gdiplus::Color kColDark(255, 28, 25, 22);           // #1C1916 深墨黑主色
static const Gdiplus::Color kColDarkHover(255, 52, 47, 42);      // #342F2A 深墨懸停
static const Gdiplus::Color kColSection(255, 78, 66, 55);        // #4E4237 清晰暖深棕
static const Gdiplus::Color kColInfoText(255, 68, 57, 48);       // #443930 清晰資訊文字
static const Gdiplus::Color kColTrackBg(255, 232, 215, 198);     // #E8D7C6 滑軌底色
static const Gdiplus::Color kColToggleOff(255, 218, 200, 181);   // #DAC8B5 開關關閉色
static const Gdiplus::Color kColDivider(255, 230, 212, 192);     // #E6D4C0 分隔線
static const Gdiplus::Color kColWhite(255, 255, 255, 255);

enum class UiItemId {
    None = 0,
    BtnOpen,
    BtnFit,
    BtnIso,
    BtnFront,
    BtnRight,
    BtnTop,
    SliderOuter,
    SliderInner,
    ToggleInnerHoles,
    ToggleHideTangent,
    TogglePerspective,
    ToggleTransparent,
    ToggleHighRes,
    BtnExport
};

enum class NavMode {
    None = 0,
    Rotate,
    Pan,
    Zoom
};

struct UiRect {
    float x = 0, y = 0, w = 0, h = 0;
    bool Contains(float px, float py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct PanelLayout {
    UiRect statusPill;
    UiRect btnOpen;
    UiRect btnFit;
    UiRect btnIso;
    UiRect btnFront;
    UiRect btnRight;
    UiRect btnTop;

    UiRect cardWeights;
    UiRect sliderOuterHit;
    UiRect sliderOuterTrack;
    UiRect sliderInnerHit;
    UiRect sliderInnerTrack;

    UiRect cardDisplay;
    UiRect toggleInnerHoles;
    UiRect toggleHideTangent;
    UiRect togglePerspective;

    UiRect cardExport;
    UiRect toggleTransparent;
    UiRect toggleHighRes;
    UiRect btnExport;

    UiRect cardInfo;
};

struct LoadedStepResult {
    TopoDS_Shape shape;
    std::wstring fileName;
    double elapsedSec = 0.0;
    double sizeX = 0.0;
    double sizeY = 0.0;
    double sizeZ = 0.0;
    gp_Pnt center = gp_Pnt(0, 0, 0);
};

struct AppState {
    HWND hwndMain = nullptr;
    HWND hwndPanel = nullptr;
    HWND hwndViewGL = nullptr;
    HWND hwndViewComp = nullptr;

    ULONG_PTR gdiplusToken = 0;
    Gdiplus::Bitmap* catSprite = nullptr;
    IStream* catSpriteStream = nullptr;
    float dpiScale = 1.0f;
    int panelWidth = 324;

    // UI interactive state
    PanelLayout layout;
    UiItemId hoverItem = UiItemId::None;
    UiItemId pressedItem = UiItemId::None;
    UiItemId draggingSlider = UiItemId::None;
    bool trackingMouse = false;

    // Status feedback badge, progress bar & info text
    bool statusBusy = false;
    std::wstring statusBadgeText = L"已就緒";
    std::wstring modelInfoText;
    std::chrono::steady_clock::time_point loadStartTime;
    std::atomic<double> loadProgress{0.0}; // 0.0 .. 1.0
    uint32_t loadAnimTick = 0;
    std::mutex progressMutex;
    std::wstring loadingStageText;

    // OpenCASCADE objects
    Handle(Aspect_DisplayConnection) displayConn;
    Handle(OpenGl_GraphicDriver) graphicDriver;
    Handle(V3d_Viewer) viewer;
    Handle(V3d_View) view;
    Handle(AIS_InteractiveContext) context;
    Handle(AIS_Shape) currentShape;
    gp_Pnt modelCenter = gp_Pnt(0.0, 0.0, 0.0);

    // Line-art settings
    float outerWidth = 4.0f;          // 0.0 ~ 12.0 px (2D outermost silhouette)
    float innerWidth = 1.0f;          // 0.0 ~ 5.0 px  (B-Rep inner feature lines)
    bool includeInnerHoles = false;   // false = pure outermost perimeter only
    bool hideTangentEdges = false;    // false = GeomAbs_CN (show ALL edges)
    bool usePerspective = false;
    bool transparentExport = false;
    bool highResExport = true;

    // Creo-style camera navigation state
    NavMode navMode = NavMode::None;
    gp_Pnt rotPivot = gp_Pnt(0.0, 0.0, 0.0);
    int lastX = 0;
    int lastY = 0;

    std::atomic<bool> isLoading{false};
    std::atomic<bool> isClosing{false};

    // Cached 2D screen-space buffers for 2ms instant Outer & Inner slider response
    int compWidth = 0;
    int compHeight = 0;
    bool hasComposite = false;
    std::vector<float> cachedInnerInk;    // W * H [0..1] anti-aliased B-Rep inner lines
    std::vector<float> cachedInnerDist;   // W * H Euclidean distance to inner lines
    std::vector<uint8_t> cachedObjMask;   // W * H (0 = background, 1 = model)
    std::vector<float> cachedOuterDist;   // W * H Euclidean distance to 2D outermost silhouette
    bool cachedInnerHolesFlag = false;
    std::vector<uint8_t> compBGRA;        // W * H * 4 top-down BGRA for instant GDI display
};

static AppState g_app;

// -----------------------------------------------------------------------------
// Real-Time Progress Stream Buffer & OCCT Message_ProgressIndicator
// -----------------------------------------------------------------------------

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
        if (gptr() < egptr()) {
            return traits_type::to_int_type(*gptr());
        }
        m_file.read(m_buf.data(), static_cast<std::streamsize>(m_buf.size()));
        std::streamsize n = m_file.gcount();
        if (n <= 0) {
            return traits_type::eof();
        }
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

// -----------------------------------------------------------------------------
// Helpers: DPI, UTF-8, Formatting, Immediate UI Feedback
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

static void ApplyThemedTitleBar(HWND hwnd) {
    HMODULE hDwm = LoadLibraryW(L"dwmapi.dll");
    if (!hDwm) return;
    using DwmSetAttrFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    auto fn = reinterpret_cast<DwmSetAttrFn>(GetProcAddress(hDwm, "DwmSetWindowAttribute"));
    if (fn) {
        // Windows 11 native title bar theming: warm cream #FAF3E8 caption + charcoal #1C1916 text
        constexpr DWORD kDwmwaBorderColor  = 34;
        constexpr DWORD kDwmwaCaptionColor = 35;
        constexpr DWORD kDwmwaTextColor    = 36;
        COLORREF captionCol = RGB(250, 243, 232);
        COLORREF textCol    = RGB(28, 25, 22);
        COLORREF borderCol  = RGB(230, 212, 192);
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

static float Sf(float px) {
    return px * g_app.dpiScale;
}

static int Si(float px) {
    return static_cast<int>(std::lround(px * g_app.dpiScale));
}

static std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], len, nullptr, nullptr);
    return out;
}

static std::wstring FormatFloat1(float val) {
    std::wostringstream oss;
    oss << std::fixed << std::setprecision(1) << val;
    return oss.str();
}

static void RepaintPanelNow() {
    if (!g_app.hwndPanel) return;
    InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
    UpdateWindow(g_app.hwndPanel);
}

static void SetStatusBadge(bool busy, const std::wstring& text, bool repaintImmediately = true) {
    g_app.statusBusy = busy;
    g_app.statusBadgeText = text;
    if (repaintImmediately) {
        RepaintPanelNow();
    } else if (g_app.hwndPanel) {
        InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
    }
}

// -----------------------------------------------------------------------------
// Exact O(W*H) 2D Euclidean Distance Transform (Felzenszwalb & Huttenlocher)
// -----------------------------------------------------------------------------

static void EDT1D(const float* f, float* d, int n, std::vector<int>& v, std::vector<double>& z) {
    int k = 0;
    v[0] = 0;
    z[0] = -1e30;
    z[1] = +1e30;
    for (int q = 1; q < n; ++q) {
        double fq = static_cast<double>(f[q]) + static_cast<double>(q) * q;
        double s = 0.0;
        while (true) {
            int r = v[k];
            double fr = static_cast<double>(f[r]) + static_cast<double>(r) * r;
            s = (fq - fr) / (2.0 * static_cast<double>(q - r));
            if (s <= z[k]) {
                --k;
                if (k < 0) {
                    k = 0;
                    break;
                }
            } else {
                break;
            }
        }
        ++k;
        v[k] = q;
        z[k] = s;
        z[k + 1] = +1e30;
    }
    k = 0;
    for (int q = 0; q < n; ++q) {
        while (z[k + 1] < static_cast<double>(q)) {
            ++k;
        }
        int r = v[k];
        float diff = static_cast<float>(q - r);
        d[q] = diff * diff + f[r];
    }
}

static void RunEDT2D(int w, int h, std::vector<float>& grid) {
    const int maxDim = std::max(w, h);
    std::vector<int> v(static_cast<size_t>(maxDim));
    std::vector<double> z(static_cast<size_t>(maxDim) + 1);
    std::vector<float> colIn(static_cast<size_t>(h));
    std::vector<float> colOut(static_cast<size_t>(h));
    std::vector<float> rowOut(static_cast<size_t>(w));

    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            colIn[y] = grid[static_cast<size_t>(y) * w + x];
        }
        EDT1D(colIn.data(), colOut.data(), h, v, z);
        for (int y = 0; y < h; ++y) {
            grid[static_cast<size_t>(y) * w + x] = colOut[y];
        }
    }

    for (int y = 0; y < h; ++y) {
        float* rowPtr = grid.data() + static_cast<size_t>(y) * w;
        EDT1D(rowPtr, rowOut.data(), w, v, z);
        for (int x = 0; x < w; ++x) {
            rowPtr[x] = std::sqrt(std::max(0.0f, rowOut[x]));
        }
    }
}

static void ComputeOuterSilhouetteEDT(
    int w, int h,
    const std::vector<uint8_t>& objMask,
    bool includeInnerHoles,
    std::vector<float>& outDist)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    constexpr float kInf = 1e9f;
    outDist.assign(total, kInf);
    if (objMask.size() != total) return;

    // Step 1: Flood-fill exterior background from all 4 borders
    std::vector<uint8_t> exteriorBg(total, 0);
    std::vector<int> queue;
    queue.reserve(total / 4);

    auto pushIfBg = [&](int x, int y) {
        size_t idx = static_cast<size_t>(y) * w + x;
        if (objMask[idx] == 0 && exteriorBg[idx] == 0) {
            exteriorBg[idx] = 1;
            queue.push_back(static_cast<int>(idx));
        }
    };

    for (int x = 0; x < w; ++x) {
        pushIfBg(x, 0);
        pushIfBg(x, h - 1);
    }
    for (int y = 1; y < h - 1; ++y) {
        pushIfBg(0, y);
        pushIfBg(w - 1, y);
    }

    size_t head = 0;
    while (head < queue.size()) {
        int idx = queue[head++];
        int x = idx % w;
        int y = idx / w;
        if (x > 0) pushIfBg(x - 1, y);
        if (x + 1 < w) pushIfBg(x + 1, y);
        if (y > 0) pushIfBg(x, y - 1);
        if (y + 1 < h) pushIfBg(x, y + 1);
    }

    std::vector<uint8_t> bgBoundaryMask = exteriorBg;
    if (includeInnerHoles) {
        std::vector<uint8_t> visited(total, 0);
        std::vector<int> comp;
        for (size_t i = 0; i < total; ++i) {
            if (objMask[i] == 0 && exteriorBg[i] == 0 && visited[i] == 0) {
                comp.clear();
                visited[i] = 1;
                comp.push_back(static_cast<int>(i));
                size_t ch = 0;
                while (ch < comp.size()) {
                    int cIdx = comp[ch++];
                    int cx = cIdx % w;
                    int cy = cIdx / w;
                    auto tryN = [&](int nx, int ny) {
                        size_t ni = static_cast<size_t>(ny) * w + nx;
                        if (objMask[ni] == 0 && exteriorBg[ni] == 0 && visited[ni] == 0) {
                            visited[ni] = 1;
                            comp.push_back(static_cast<int>(ni));
                        }
                    };
                    if (cx > 0) tryN(cx - 1, cy);
                    if (cx + 1 < w) tryN(cx + 1, cy);
                    if (cy > 0) tryN(cx, cy - 1);
                    if (cy + 1 < h) tryN(cx, cy + 1);
                }
                if (comp.size() >= 24) {
                    for (int cIdx : comp) {
                        bgBoundaryMask[static_cast<size_t>(cIdx)] = 1;
                    }
                }
            }
        }
    }

    bool anySeed = false;
    for (int y = 0; y < h; ++y) {
        const size_t row = static_cast<size_t>(y) * w;
        for (int x = 0; x < w; ++x) {
            const size_t idx = row + x;
            if (objMask[idx] == 0) continue;

            bool touchesBg = false;
            if (x > 0 && bgBoundaryMask[idx - 1]) touchesBg = true;
            else if (x + 1 < w && bgBoundaryMask[idx + 1]) touchesBg = true;
            else if (y > 0 && bgBoundaryMask[idx - w]) touchesBg = true;
            else if (y + 1 < h && bgBoundaryMask[idx + w]) touchesBg = true;

            if (touchesBg) {
                outDist[idx] = 0.0f;
                anySeed = true;
            }
        }
    }

    if (anySeed) {
        RunEDT2D(w, h, outDist);
    }
}

static void ComputeInnerLinesEDT(
    int w, int h,
    const std::vector<float>& innerInk,
    std::vector<float>& outDist)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    constexpr float kInf = 1e9f;
    outDist.assign(total, kInf);
    if (innerInk.size() != total) return;

    bool anySeed = false;
    for (size_t i = 0; i < total; ++i) {
        if (innerInk[i] > 0.35f) {
            outDist[i] = 0.0f;
            anySeed = true;
        }
    }
    if (anySeed) {
        RunEDT2D(w, h, outDist);
    }
}

static void CompositeLineArtBGRA(
    int w, int h,
    const std::vector<float>& innerInk,
    const std::vector<float>& innerDist,
    const std::vector<uint8_t>& objMask,
    const std::vector<float>& outerDist,
    float outerWidthPx,
    float innerWidthPx,
    bool transparentBg,
    std::vector<uint8_t>& outBGRA)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    outBGRA.resize(total * 4);

    const bool drawOuter = (outerWidthPx > 0.05f) && (outerDist.size() == total);
    const float outerHalf = outerWidthPx * 0.5f;

    const bool drawInner = (innerWidthPx > 0.05f) && (innerInk.size() == total);
    const bool dilateInner = drawInner && (innerWidthPx > 1.05f) && (innerDist.size() == total);
    const float innerExtraHalf = (innerWidthPx - 1.0f) * 0.5f;

    for (size_t i = 0; i < total; ++i) {
        float inVal = 0.0f;
        if (drawInner) {
            if (!dilateInner) {
                inVal = std::clamp(innerInk[i] * innerWidthPx, 0.0f, 1.0f);
            } else {
                float baseIn = innerInk[i];
                float dIn = innerDist[i];
                float dilIn = (dIn < innerExtraHalf + 1.0f)
                                  ? std::clamp(innerExtraHalf + 0.5f - dIn, 0.0f, 1.0f)
                                  : 0.0f;
                inVal = std::max(baseIn, dilIn);
            }
        }

        float outVal = 0.0f;
        if (drawOuter) {
            float dOut = outerDist[i];
            if (dOut < outerHalf + 1.0f) {
                outVal = std::clamp(outerHalf + 0.5f - dOut, 0.0f, 1.0f);
            }
        }

        float ink = std::max(inVal, outVal);

        if (!transparentBg) {
            float inv = 1.0f - ink;
            outBGRA[i * 4 + 0] = static_cast<uint8_t>(std::lround(kCanvasB * inv));
            outBGRA[i * 4 + 1] = static_cast<uint8_t>(std::lround(kCanvasG * inv));
            outBGRA[i * 4 + 2] = static_cast<uint8_t>(std::lround(kCanvasR * inv));
            outBGRA[i * 4 + 3] = 255;
        } else {
            bool inside = (objMask.size() == total) ? (objMask[i] != 0) : (ink > 0.0f);
            if (inside) {
                uint8_t c = static_cast<uint8_t>(std::lround(255.0f * (1.0f - ink)));
                outBGRA[i * 4 + 0] = c;
                outBGRA[i * 4 + 1] = c;
                outBGRA[i * 4 + 2] = c;
                outBGRA[i * 4 + 3] = 255;
            } else {
                uint8_t a = static_cast<uint8_t>(std::lround(255.0f * ink));
                outBGRA[i * 4 + 0] = 0;
                outBGRA[i * 4 + 1] = 0;
                outBGRA[i * 4 + 2] = 0;
                outBGRA[i * 4 + 3] = a;
            }
        }
    }
}

// -----------------------------------------------------------------------------
// Windows WIC PNG Export (native UTF-16 path + full RGBA support)
// -----------------------------------------------------------------------------

static bool SaveBGRAtoPNG(const std::wstring& wpath, int width, int height, const uint8_t* bgraData) {
    if (!bgraData || width <= 0 || height <= 0) return false;

    IWICImagingFactory* factory = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;

    HRESULT hr = CoCreateInstance(
        CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (SUCCEEDED(hr)) hr = factory->CreateStream(&stream);
    if (SUCCEEDED(hr)) hr = stream->InitializeFromFilename(wpath.c_str(), GENERIC_WRITE);
    if (SUCCEEDED(hr)) hr = factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder);
    if (SUCCEEDED(hr)) hr = encoder->Initialize(stream, WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr)) hr = encoder->CreateNewFrame(&frame, nullptr);
    if (SUCCEEDED(hr)) hr = frame->Initialize(nullptr);
    if (SUCCEEDED(hr)) hr = frame->SetSize(static_cast<UINT>(width), static_cast<UINT>(height));

    WICPixelFormatGUID pixFmt = GUID_WICPixelFormat32bppBGRA;
    if (SUCCEEDED(hr)) hr = frame->SetPixelFormat(&pixFmt);

    const UINT stride = static_cast<UINT>(width) * 4;
    const UINT bufSize = stride * static_cast<UINT>(height);
    if (SUCCEEDED(hr)) {
        hr = frame->WritePixels(
            static_cast<UINT>(height), stride, bufSize, const_cast<BYTE*>(bgraData));
    }
    if (SUCCEEDED(hr)) hr = frame->Commit();
    if (SUCCEEDED(hr)) hr = encoder->Commit();

    if (frame) frame->Release();
    if (encoder) encoder->Release();
    if (stream) stream->Release();
    if (factory) factory->Release();

    return SUCCEEDED(hr);
}

// -----------------------------------------------------------------------------
// Zero-Flash Offscreen Capture: Beauty RGB + Imperceptible White-Tint Mask RGB
// -----------------------------------------------------------------------------

static bool CaptureColorAndMask(
    int w, int h,
    std::vector<float>& outInnerInk,
    std::vector<uint8_t>& outObjMask)
{
    if (g_app.view.IsNull() || w <= 2 || h <= 2) return false;

    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    Quantity_Color whiteBg(kCanvasR / 255.0, kCanvasG / 255.0, kCanvasB / 255.0, Quantity_TOC_RGB);
    // Visually indistinguishable from white (#F4F9FF), yet B-R = 11 while grayscale model has B-R = 0!
    // Eliminates any pink/magenta flash completely!
    Quantity_Color subtleMaskBg(244.0 / 255.0, 249.0 / 255.0, 255.0 / 255.0, Quantity_TOC_RGB);

    auto& rParams = g_app.view->ChangeRenderingParams();
    int prevMsaa = rParams.NbMsaaSamples;

    // Pass 1: Beauty Pass (MSAA 4x, pure white background + unlit white model + black 1px B-Rep lines)
    g_app.view->SetBackgroundColor(whiteBg);
    rParams.NbMsaaSamples = 4;

    Image_PixMap colorImg;
    if (!colorImg.InitZero(Image_Format_RGB, static_cast<size_t>(w), static_cast<size_t>(h))) {
        rParams.NbMsaaSamples = prevMsaa;
        return false;
    }
    colorImg.SetTopDown(true);

    V3d_ImageDumpOptions optsColor;
    optsColor.Width = w;
    optsColor.Height = h;
    optsColor.BufferType = Graphic3d_BT_RGB;
    optsColor.ToAdjustAspect = true;

    if (!g_app.view->ToPixMap(colorImg, optsColor)) {
        rParams.NbMsaaSamples = prevMsaa;
        return false;
    }

    outInnerInk.resize(total);
    for (int y = 0; y < h; ++y) {
        const uint8_t* row = colorImg.Row(static_cast<size_t>(y));
        const size_t base = static_cast<size_t>(y) * w;
        for (int x = 0; x < w; ++x) {
            uint8_t r = row[x * 3 + 0];
            uint8_t g = row[x * 3 + 1];
            uint8_t b = row[x * 3 + 2];
            float lum = (0.299f * r + 0.587f * g + 0.114f * b) / 255.0f;
            outInnerInk[base + x] = std::clamp(1.0f - lum, 0.0f, 1.0f);
        }
    }

    // Pass 2: Subtle White-Tint Mask Pass (MSAA 0 -> zero flash, 100% GPU-proof mask!)
    g_app.view->SetBackgroundColor(subtleMaskBg);
    rParams.NbMsaaSamples = 0;

    Image_PixMap maskImg;
    bool okMask = maskImg.InitZero(Image_Format_RGB, static_cast<size_t>(w), static_cast<size_t>(h));
    if (okMask) {
        maskImg.SetTopDown(true);
        V3d_ImageDumpOptions optsMask;
        optsMask.Width = w;
        optsMask.Height = h;
        optsMask.BufferType = Graphic3d_BT_RGB;
        optsMask.ToAdjustAspect = true;
        okMask = g_app.view->ToPixMap(maskImg, optsMask);
    }

    // Restore pure white background and MSAA immediately
    g_app.view->SetBackgroundColor(whiteBg);
    rParams.NbMsaaSamples = prevMsaa;

    outObjMask.assign(total, 0);
    if (okMask) {
        for (int y = 0; y < h; ++y) {
            const uint8_t* row = maskImg.Row(static_cast<size_t>(y));
            const size_t base = static_cast<size_t>(y) * w;
            for (int x = 0; x < w; ++x) {
                int r = row[x * 3 + 0];
                int b = row[x * 3 + 2];
                // Model pixels are strictly grayscale (|b - r| <= 1); subtle white bg has b - r == 11
                bool isBg = (b - r) >= 5;
                outObjMask[base + x] = isBg ? 0 : 1;
            }
        }
    }

    return true;
}

static void HideCompositeOverlay() {
    g_app.hasComposite = false;
    if (g_app.hwndViewComp && IsWindowVisible(g_app.hwndViewComp)) {
        ShowWindow(g_app.hwndViewComp, SW_HIDE);
    }
}

static void RecompositeFromCache(const std::wstring& doneLabel = L"") {
    if (g_app.compWidth <= 0 || g_app.compHeight <= 0 ||
        g_app.cachedInnerInk.empty() || g_app.cachedObjMask.empty()) {
        return;
    }

    if (g_app.cachedOuterDist.empty() || g_app.cachedInnerHolesFlag != g_app.includeInnerHoles) {
        ComputeOuterSilhouetteEDT(
            g_app.compWidth, g_app.compHeight,
            g_app.cachedObjMask, g_app.includeInnerHoles,
            g_app.cachedOuterDist);
        g_app.cachedInnerHolesFlag = g_app.includeInnerHoles;
    }

    if (g_app.cachedInnerDist.empty()) {
        ComputeInnerLinesEDT(
            g_app.compWidth, g_app.compHeight,
            g_app.cachedInnerInk, g_app.cachedInnerDist);
    }

    CompositeLineArtBGRA(
        g_app.compWidth, g_app.compHeight,
        g_app.cachedInnerInk, g_app.cachedInnerDist,
        g_app.cachedObjMask, g_app.cachedOuterDist,
        g_app.outerWidth, g_app.innerWidth, false, g_app.compBGRA);

    g_app.hasComposite = true;
    if (g_app.hwndViewComp) {
        SetWindowPos(g_app.hwndViewComp, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOACTIVATE);
        InvalidateRect(g_app.hwndViewComp, nullptr, FALSE);
        UpdateWindow(g_app.hwndViewComp);
    }

    if (!doneLabel.empty() && !g_app.isLoading.load()) {
        SetStatusBadge(false, doneLabel, false);
        if (g_app.hwndPanel) InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
    }
}

static void UpdateCompositeView() {
    if (g_app.view.IsNull() || !g_app.hwndViewGL) return;
    if (g_app.navMode != NavMode::None) return;

    RECT rc;
    GetClientRect(g_app.hwndViewGL, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 4 || h <= 4) return;

    auto t0 = std::chrono::steady_clock::now();
    if (!g_app.isLoading.load()) {
        SetStatusBadge(true, L"正在運算 2D 最外圍輪廓...", true);
    }

    if (!CaptureColorAndMask(w, h, g_app.cachedInnerInk, g_app.cachedObjMask)) {
        HideCompositeOverlay();
        g_app.view->Redraw();
        if (!g_app.isLoading.load()) {
            SetStatusBadge(false, L"已就緒（即時模式）", true);
        }
        return;
    }

    g_app.compWidth = w;
    g_app.compHeight = h;
    g_app.cachedOuterDist.clear();
    g_app.cachedInnerDist.clear();

    RecompositeFromCache();

    auto t1 = std::chrono::steady_clock::now();
    long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    if (!g_app.isLoading.load()) {
        std::wostringstream oss;
        oss << L"已完成｜輪廓更新 (" << ms << L" ms)";
        SetStatusBadge(false, oss.str(), true);
    }
}

static void ScheduleRecomposite(UINT delayMs = 140) {
    if (g_app.hwndViewGL) {
        SetTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE, delayMs, nullptr);
    }
}

// -----------------------------------------------------------------------------
// OCCT Shape & Style Management
// -----------------------------------------------------------------------------

static void ApplyShapeLineStyles(bool recomputeGeometry, bool updateComposite) {
    if (g_app.currentShape.IsNull() || g_app.context.IsNull()) return;

    Quantity_Color whiteCol(kCanvasR / 255.0, kCanvasG / 255.0, kCanvasB / 255.0, Quantity_TOC_RGB);
    Handle(Prs3d_Drawer) drawer = g_app.currentShape->Attributes();

    drawer->SetupOwnShadingAspect();
    Handle(Prs3d_ShadingAspect) shAspect = drawer->ShadingAspect();
    if (!shAspect.IsNull() && !shAspect->Aspect().IsNull()) {
        shAspect->Aspect()->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);
        shAspect->Aspect()->SetInteriorColor(whiteCol);
        shAspect->Aspect()->SetFaceCulling(Graphic3d_TypeOfBackfacingModel_DoubleSided);
        shAspect->Aspect()->SetPolygonOffsets(Aspect_POM_Fill, 2.0f, 4.0f);
    }

    drawer->SetDeviationAngle(0.22);
    drawer->SetDeviationCoefficient(0.0006);
    drawer->SetFaceBoundaryDraw(Standard_True);
    drawer->SetFaceBoundaryUpperContinuity(g_app.hideTangentEdges ? GeomAbs_C0 : GeomAbs_CN);
    drawer->SetupOwnFaceBoundaryAspect();
    drawer->SetFaceBoundaryAspect(new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, 1.0f));
    drawer->SetWireAspect(new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, 1.0f));
    drawer->SetFreeBoundaryAspect(new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, 1.0f));
    drawer->SetUnFreeBoundaryAspect(new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, 1.0f));

    if (!g_app.view.IsNull()) {
        g_app.view->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);
        g_app.view->SetComputedMode(Standard_False);
        g_app.view->Camera()->SetProjectionType(
            g_app.usePerspective
                ? Graphic3d_Camera::Projection_Perspective
                : Graphic3d_Camera::Projection_Orthographic);
    }

    if (recomputeGeometry) {
        SetStatusBadge(true, L"正在重新計算特徵邊...", true);
        HCURSOR prevCur = SetCursor(LoadCursor(nullptr, IDC_WAIT));
        g_app.context->Redisplay(g_app.currentShape, Standard_False);
        SetCursor(prevCur);
    } else {
        g_app.currentShape->SynchronizeAspects();
    }

    if (updateComposite && !g_app.view.IsNull()) {
        g_app.view->Redraw();
        UpdateCompositeView();
    }
}

static void DisplayShape(const TopoDS_Shape& shape, const gp_Pnt& center, const std::wstring& infoText) {
    if (g_app.context.IsNull() || g_app.view.IsNull()) return;

    HideCompositeOverlay();
    g_app.context->RemoveAll(Standard_False);
    g_app.currentShape = new AIS_Shape(shape);
    g_app.modelCenter = center;
    g_app.rotPivot = center;

    ApplyShapeLineStyles(false, false);
    g_app.context->Display(g_app.currentShape, AIS_Shaded, 0, Standard_False);

    g_app.view->SetProj(V3d_XposYnegZpos);
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll(1.5);
    g_app.view->Redraw();

    g_app.modelInfoText = infoText;
    UpdateCompositeView();
}

static TopoDS_Shape BuildDefaultDemoShape(gp_Pnt& outCenter) {
    outCenter = gp_Pnt(0.0, 0.0, 27.0);
    try {
        TopoDS_Shape body = BRepPrimAPI_MakeBox(gp_Pnt(-50.0, -30.0, 0.0), gp_Pnt(50.0, 30.0, 36.0)).Shape();

        BRepFilletAPI_MakeFillet fil(body);
        for (TopExp_Explorer exp(body, TopAbs_EDGE); exp.More(); exp.Next()) {
            const TopoDS_Edge& e = TopoDS::Edge(exp.Current());
            Bnd_Box eb;
            BRepBndLib::Add(e, eb);
            double x1, y1, z1, x2, y2, z2;
            eb.Get(x1, y1, z1, x2, y2, z2);
            if ((x2 - x1) < 1e-3 && (y2 - y1) < 1e-3 && (z2 - z1) > 1.0) {
                fil.Add(10.0, e);
            }
        }
        fil.Build();
        if (fil.IsDone()) body = fil.Shape();

        TopoDS_Shape boss = BRepPrimAPI_MakeBox(gp_Pnt(-38.0, -18.0, 36.0), gp_Pnt(-4.0, 18.0, 54.0)).Shape();
        BRepAlgoAPI_Fuse fuser(body, boss);
        if (fuser.IsDone()) body = fuser.Shape();

        TopoDS_Shape cyl = BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(22.0, 0.0, -5.0), gp_Dir(0.0, 0.0, 1.0)), 13.0, 50.0).Shape();
        BRepAlgoAPI_Cut cutter(body, cyl);
        if (cutter.IsDone()) body = cutter.Shape();

        BRepMesh_IncrementalMesh mesher(body, 0.08, Standard_False, 0.2, Standard_True);
        mesher.Perform();
        return body;
    } catch (...) {
        outCenter = gp_Pnt(50.0, 30.0, 20.0);
        return BRepPrimAPI_MakeBox(100.0, 60.0, 40.0).Shape();
    }
}

// -----------------------------------------------------------------------------
// Async STEP Loading with Real 0% -> 100% Progress Bar
// -----------------------------------------------------------------------------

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

static void LoadStepAsync(std::wstring wpath) {
    if (g_app.isLoading.exchange(true)) return;

    g_app.loadStartTime = std::chrono::steady_clock::now();
    g_app.loadProgress.store(0.02, std::memory_order_relaxed);
    g_app.loadAnimTick = 0;
    SetLoadingStage(L"讀取 STEP");
    SetStatusBadge(true, L"載入中 · 讀取 STEP (0.0s)", true);
    SetTimer(g_app.hwndMain, TIMER_LOAD_TICK, 90, nullptr);

    std::thread([wpath]() {
        auto t0 = std::chrono::steady_clock::now();
        std::filesystem::path fsPath(wpath);
        std::wstring fileName = fsPath.filename().wstring();

        try {
            std::error_code ec;
            uint64_t totalBytes = std::filesystem::file_size(fsPath, ec);
            if (ec || totalBytes == 0) totalBytes = 1;

            std::ifstream rawFile(fsPath, std::ios::binary);
            if (!rawFile.is_open()) {
                g_app.isLoading = false;
                PostFailMessage(L"無法開啟檔案（請確認檔案存在且未被其他程式鎖定）：\n" + wpath);
                return;
            }

            // Stage 1 (0% -> 40%): Stream read with real byte counter
            CountingFileBuf countBuf(rawFile, totalBytes, g_app.loadProgress, 0.02, 0.40);
            std::istream countingStream(&countBuf);

            std::string utf8Name = WideToUtf8(fileName);
            STEPControl_Reader reader;
            IFSelect_ReturnStatus status = reader.ReadStream(utf8Name.c_str(), countingStream);
            rawFile.close();

            if (status != IFSelect_RetDone) {
                g_app.isLoading = false;
                PostFailMessage(L"STEP 解析失敗 [" + StatusToString(status) + L"]：\n" + fileName);
                return;
            }

            // Stage 2 (40% -> 72%): Transfer B-Rep roots with OCCT progress indicator
            g_app.loadProgress.store(0.40, std::memory_order_relaxed);
            SetLoadingStage(L"轉換幾何");
            Handle(AppProgressIndicator) piTransfer = new AppProgressIndicator(g_app.loadProgress, 0.40, 0.72);
            reader.TransferRoots(piTransfer->Start());

            TopoDS_Shape shape = reader.OneShape();
            if (shape.IsNull()) {
                g_app.isLoading = false;
                PostFailMessage(L"此 STEP 檔未包含可顯示的 3D 幾何實體：\n" + fileName);
                return;
            }

            Bnd_Box bbox;
            BRepBndLib::Add(shape, bbox);
            double x1 = 0, y1 = 0, z1 = 0, x2 = 0, y2 = 0, z2 = 0;
            double linDefl = 0.25;
            gp_Pnt center(0.0, 0.0, 0.0);
            if (!bbox.IsVoid()) {
                bbox.Get(x1, y1, z1, x2, y2, z2);
                center = gp_Pnt((x1 + x2) * 0.5, (y1 + y2) * 0.5, (z1 + z2) * 0.5);
                double dx = x2 - x1, dy = y2 - y1, dz = z2 - z1;
                double diag = std::sqrt(dx * dx + dy * dy + dz * dz);
                if (diag > 1e-6) {
                    linDefl = std::clamp(diag * 0.0008, 0.02, 1.5);
                }
            }

            // Stage 3 (72% -> 98%): Multi-threaded meshing with OCCT progress indicator
            g_app.loadProgress.store(0.72, std::memory_order_relaxed);
            SetLoadingStage(L"建立網格");
            Handle(AppProgressIndicator) piMesh = new AppProgressIndicator(g_app.loadProgress, 0.72, 0.98);
            BRepMesh_IncrementalMesh mesher;
            mesher.SetShape(shape);
            mesher.ChangeParameters().Deflection = linDefl;
            mesher.ChangeParameters().Relative = Standard_False;
            mesher.ChangeParameters().Angle = 0.25;
            mesher.ChangeParameters().InParallel = Standard_True;
            mesher.Perform(piMesh->Start());

            g_app.loadProgress.store(1.0, std::memory_order_relaxed);

            auto t1 = std::chrono::steady_clock::now();
            double sec = std::chrono::duration<double>(t1 - t0).count();

            auto* res = new LoadedStepResult();
            res->shape = shape;
            res->fileName = fileName;
            res->elapsedSec = sec;
            res->sizeX = x2 - x1;
            res->sizeY = y2 - y1;
            res->sizeZ = z2 - z1;
            res->center = center;

            g_app.isLoading = false;
            if (g_app.isClosing.load() ||
                !PostMessageW(g_app.hwndMain, WM_STEP_LOADED, reinterpret_cast<WPARAM>(res), 0)) {
                delete res;
            }
        } catch (const std::exception& ex) {
            g_app.isLoading = false;
            std::string whatStr = ex.what() ? ex.what() : "Unknown exception";
            std::wstring wWhat(whatStr.begin(), whatStr.end());
            PostFailMessage(L"讀取 STEP 時發生例外錯誤：\n" + wWhat);
        } catch (...) {
            g_app.isLoading = false;
            PostFailMessage(L"讀取 STEP 時發生未知錯誤：\n" + fileName);
        }
    }).detach();
}

static void OpenStepDialog() {
    wchar_t filename[4096] = L"";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwndMain;
    ofn.lpstrFilter = L"STEP 檔案 (*.stp;*.step)\0*.stp;*.step\0所有檔案 (*.*)\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = 4096;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        LoadStepAsync(filename);
    }
}

static void SaveScreenshotDialog() {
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

    float scale = g_app.highResExport ? 2.0f : 1.0f;
    if (baseW * scale > 4096.0f) scale = 4096.0f / static_cast<float>(baseW);
    if (baseH * scale > 4096.0f) scale = std::min(scale, 4096.0f / static_cast<float>(baseH));
    scale = std::max(1.0f, scale);

    int expW = static_cast<int>(std::lround(baseW * scale));
    int expH = static_cast<int>(std::lround(baseH * scale));

    SetStatusBadge(true, L"正在算圖並匯出高畫質 PNG...", true);
    HCURSOR prevCur = SetCursor(LoadCursor(nullptr, IDC_WAIT));

    std::vector<float> expInnerInk;
    std::vector<uint8_t> expObjMask;
    bool okCap = CaptureColorAndMask(expW, expH, expInnerInk, expObjMask);

    if (!okCap) {
        SetCursor(prevCur);
        SetStatusBadge(false, L"匯出失敗", true);
        MessageBoxW(g_app.hwndMain, L"無法擷取 3D 畫面（請嘗試關閉 2x 高解析度後再試）。",
                    L"匯出失敗", MB_OK | MB_ICONERROR);
        return;
    }

    std::vector<float> expOuterDist;
    std::vector<float> expInnerDist;
    ComputeOuterSilhouetteEDT(expW, expH, expObjMask, g_app.includeInnerHoles, expOuterDist);
    ComputeInnerLinesEDT(expW, expH, expInnerInk, expInnerDist);

    std::vector<uint8_t> expBGRA;
    CompositeLineArtBGRA(
        expW, expH,
        expInnerInk, expInnerDist,
        expObjMask, expOuterDist,
        g_app.outerWidth * scale, g_app.innerWidth * scale,
        g_app.transparentExport, expBGRA);

    bool okSave = SaveBGRAtoPNG(filename, expW, expH, expBGRA.data());
    SetCursor(prevCur);

    if (okSave) {
        std::wostringstream oss;
        oss << L"已匯出 (" << expW << L"×" << expH << L")";
        SetStatusBadge(false, oss.str(), true);

        std::wostringstream msg;
        msg << L"PNG 線稿已儲存完成！\n解析度：" << expW << L" × " << expH
            << L"\n檔名：" << std::filesystem::path(filename).filename().wstring();
        MessageBoxW(g_app.hwndMain, msg.str().c_str(), L"ID LineViewer OCCT", MB_OK | MB_ICONINFORMATION);
    } else {
        SetStatusBadge(false, L"寫入 PNG 失敗", true);
        MessageBoxW(g_app.hwndMain, L"寫入 PNG 檔案失敗，請確認目標資料夾有寫入權限。",
                    L"匯出失敗", MB_OK | MB_ICONERROR);
    }
}

// -----------------------------------------------------------------------------
// Creo-Style 3D Navigation + Exact Click-Point 3D Pivot Rotation
//   - Middle Button Drag (MMB): Rotate around clicked 3D surface point
//   - Shift + Middle Drag (or RMB): Pan
//   - Mouse Wheel / Ctrl + Middle Drag: Zoom at cursor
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

static void OrbitCameraAroundPivot(int dx, int dy) {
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

static void ResetAndFitView() {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll(1.5);
    g_app.view->Redraw();
    UpdateCompositeView();
}

static void SetStandardView(V3d_TypeOfOrientation orient) {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    g_app.view->SetProj(orient);
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll(1.5);
    g_app.view->Redraw();
    UpdateCompositeView();
}

static void HandleViewMouseWheel(WPARAM wParam, int clientX, int clientY) {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    int step = (delta > 0) ? 18 : -18;
    g_app.view->StartZoomAtPoint(clientX, clientY);
    g_app.view->ZoomAtPoint(0, 0, 0, step);
    g_app.view->ZFitAll(1.5);
    g_app.view->Redraw();
    ScheduleRecomposite(150);
}

static void StartNavInteraction(NavMode mode, int x, int y) {
    if (g_app.view.IsNull()) return;
    KillTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE);
    HideCompositeOverlay();
    SetFocus(g_app.hwndViewGL);
    SetCapture(g_app.hwndViewGL);
    g_app.navMode = mode;
    g_app.lastX = x;
    g_app.lastY = y;

    if (mode == NavMode::Rotate) {
        // Pick exact 3D surface point under cursor as rotation pivot!
        g_app.rotPivot = PickRotationPivot(x, y);
    } else if (mode == NavMode::Zoom) {
        g_app.view->StartZoomAtPoint(x, y);
    }
    g_app.view->Redraw();
}

static void HandleMiddleDown(int x, int y) {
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

static void FinishNavInteraction() {
    if (g_app.navMode == NavMode::None) return;
    g_app.navMode = NavMode::None;
    ReleaseCapture();
    if (!g_app.view.IsNull()) {
        g_app.view->ZFitAll(1.5);
    }
    UpdateCompositeView();
}

// -----------------------------------------------------------------------------
// Custom GDI+ Warm Orange + Cream Rounded Sidebar UI (Bold Microsoft JhengHei)
// -----------------------------------------------------------------------------

static void AddRoundRect(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float r) {
    if (w <= 0.0f || h <= 0.0f) return;
    r = std::min(r, std::min(w, h) * 0.5f);
    if (r <= 0.5f) {
        path.AddRectangle(Gdiplus::RectF(x, y, w, h));
        return;
    }
    float d = r * 2.0f;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

static void FillRoundRect(Gdiplus::Graphics& g, const UiRect& rc, float r, const Gdiplus::Color& col) {
    Gdiplus::GraphicsPath path;
    AddRoundRect(path, rc.x, rc.y, rc.w, rc.h, r);
    Gdiplus::SolidBrush br(col);
    g.FillPath(&br, &path);
}

static void DrawRoundRectBorder(Gdiplus::Graphics& g, const UiRect& rc, float r, const Gdiplus::Color& col, float width) {
    Gdiplus::GraphicsPath path;
    AddRoundRect(path, rc.x, rc.y, rc.w, rc.h, r);
    Gdiplus::Pen pen(col, width);
    g.DrawPath(&pen, &path);
}

static void ComputePanelLayout(int w, int h) {
    auto& L = g_app.layout;
    const float pad = Sf(15.0f);
    const float cw = static_cast<float>(w) - pad * 2.0f;
    float y = Sf(10.0f);

    // Brand header + Status/Progress pill (expands smoothly for walking cat progress bar)
    y += Sf(28.0f);
    const float statusH = g_app.isLoading.load() ? Sf(48.0f) : Sf(28.0f);
    L.statusPill = {pad, y, cw, statusH};
    y += statusH + Sf(7.0f);

    // Primary import button + fit button + 4 view pills
    L.btnOpen = {pad, y, cw, Sf(36.0f)};
    y += Sf(42.0f);

    L.btnFit = {pad, y, cw, Sf(30.0f)};
    y += Sf(36.0f);

    const float gap = Sf(6.0f);
    const float vw = (cw - gap * 3.0f) / 4.0f;
    L.btnIso   = {pad + (vw + gap) * 0.0f, y, vw, Sf(27.0f)};
    L.btnFront = {pad + (vw + gap) * 1.0f, y, vw, Sf(27.0f)};
    L.btnRight = {pad + (vw + gap) * 2.0f, y, vw, Sf(27.0f)};
    L.btnTop   = {pad + (vw + gap) * 3.0f, y, vw, Sf(27.0f)};
    y += Sf(35.0f);

    // Card 01: Line Weights
    const float cPad = Sf(12.0f);
    L.cardWeights = {pad, y, cw, Sf(130.0f)};
    L.sliderOuterHit   = {pad + cPad, y + Sf(48.0f), cw - cPad * 2.0f, Sf(24.0f)};
    L.sliderOuterTrack = {pad + cPad + Sf(8.0f), y + Sf(57.0f), cw - cPad * 2.0f - Sf(16.0f), Sf(6.0f)};
    L.sliderInnerHit   = {pad + cPad, y + Sf(98.0f), cw - cPad * 2.0f, Sf(24.0f)};
    L.sliderInnerTrack = {pad + cPad + Sf(8.0f), y + Sf(107.0f), cw - cPad * 2.0f - Sf(16.0f), Sf(6.0f)};
    y += L.cardWeights.h + Sf(8.0f);

    // Card 02: Display Options
    L.cardDisplay = {pad, y, cw, Sf(110.0f)};
    L.toggleInnerHoles  = {pad + cPad, y + Sf(28.0f), cw - cPad * 2.0f, Sf(24.0f)};
    L.toggleHideTangent = {pad + cPad, y + Sf(54.0f), cw - cPad * 2.0f, Sf(24.0f)};
    L.togglePerspective = {pad + cPad, y + Sf(80.0f), cw - cPad * 2.0f, Sf(24.0f)};
    y += L.cardDisplay.h + Sf(8.0f);

    // Card 03: Export Options & Primary Export CTA
    L.cardExport = {pad, y, cw, Sf(128.0f)};
    L.toggleTransparent = {pad + cPad, y + Sf(28.0f), cw - cPad * 2.0f, Sf(24.0f)};
    L.toggleHighRes     = {pad + cPad, y + Sf(54.0f), cw - cPad * 2.0f, Sf(24.0f)};
    L.btnExport         = {pad + cPad, y + Sf(82.0f), cw - cPad * 2.0f, Sf(36.0f)};
    y += L.cardExport.h + Sf(8.0f);

    // Footer Info Card
    float remH = std::max(Sf(76.0f), static_cast<float>(h) - y - Sf(10.0f));
    L.cardInfo = {pad, y, cw, remH};
}

static UiItemId HitTestPanel(float x, float y) {
    const auto& L = g_app.layout;
    if (L.btnOpen.Contains(x, y)) return UiItemId::BtnOpen;
    if (L.btnFit.Contains(x, y)) return UiItemId::BtnFit;
    if (L.btnIso.Contains(x, y)) return UiItemId::BtnIso;
    if (L.btnFront.Contains(x, y)) return UiItemId::BtnFront;
    if (L.btnRight.Contains(x, y)) return UiItemId::BtnRight;
    if (L.btnTop.Contains(x, y)) return UiItemId::BtnTop;
    if (L.sliderOuterHit.Contains(x, y)) return UiItemId::SliderOuter;
    if (L.sliderInnerHit.Contains(x, y)) return UiItemId::SliderInner;
    if (L.toggleInnerHoles.Contains(x, y)) return UiItemId::ToggleInnerHoles;
    if (L.toggleHideTangent.Contains(x, y)) return UiItemId::ToggleHideTangent;
    if (L.togglePerspective.Contains(x, y)) return UiItemId::TogglePerspective;
    if (L.toggleTransparent.Contains(x, y)) return UiItemId::ToggleTransparent;
    if (L.toggleHighRes.Contains(x, y)) return UiItemId::ToggleHighRes;
    if (L.btnExport.Contains(x, y)) return UiItemId::BtnExport;
    return UiItemId::None;
}

static void DrawPillButton(
    Gdiplus::Graphics& g,
    const UiRect& rc,
    const std::wstring& label,
    const Gdiplus::Font& font,
    const Gdiplus::Color& bg,
    const Gdiplus::Color& border,
    const Gdiplus::Color& textCol,
    bool drawBorder,
    bool orangeAccentDot = false)
{
    float radius = rc.h * 0.5f;
    FillRoundRect(g, rc, radius, bg);
    if (drawBorder) {
        DrawRoundRectBorder(g, rc, radius, border, Sf(1.4f));
    }

    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush txtBr(textCol);

    Gdiplus::RectF tr(rc.x, rc.y, rc.w - (orangeAccentDot ? Sf(14.0f) : 0.0f), rc.h);
    g.DrawString(label.c_str(), -1, &font, tr, &sf, &txtBr);

    if (orangeAccentDot) {
        float dotD = Sf(8.0f);
        float dx = rc.x + rc.w - Sf(20.0f);
        float dy = rc.y + (rc.h - dotD) * 0.5f;
        Gdiplus::SolidBrush dotBr(kColOrange);
        g.FillEllipse(&dotBr, dx, dy, dotD, dotD);
    }
}

static void DrawToggleRow(
    Gdiplus::Graphics& g,
    const UiRect& rc,
    const std::wstring& label,
    bool checked,
    bool hovered,
    const Gdiplus::Font& font)
{
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentNear);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush txtBr(hovered ? kColOrangeText : kColDark);
    Gdiplus::RectF tr(rc.x, rc.y, rc.w - Sf(44.0f), rc.h);
    g.DrawString(label.c_str(), -1, &font, tr, &sf, &txtBr);

    float sw = Sf(36.0f);
    float sh = Sf(20.0f);
    UiRect swRc = {rc.x + rc.w - sw, rc.y + (rc.h - sh) * 0.5f, sw, sh};
    FillRoundRect(g, swRc, sh * 0.5f, checked ? kColOrange : (hovered ? kColCardBorder : kColToggleOff));

    float knobD = Sf(14.0f);
    float knobPad = Sf(3.0f);
    float kx = checked ? (swRc.x + sw - knobPad - knobD) : (swRc.x + knobPad);
    float ky = swRc.y + knobPad;
    Gdiplus::SolidBrush knobBr(kColWhite);
    g.FillEllipse(&knobBr, kx, ky, knobD, knobD);
}

static void DrawCustomSlider(
    Gdiplus::Graphics& g,
    const UiRect& trackRc,
    float labelX, float labelY, float labelW,
    const std::wstring& title,
    float value, float minVal, float maxVal,
    bool active,
    const Gdiplus::Font& labelFont,
    const Gdiplus::Font& badgeFont)
{
    Gdiplus::StringFormat sfNear;
    sfNear.SetAlignment(Gdiplus::StringAlignmentNear);
    sfNear.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush darkBr(kColDark);
    g.DrawString(title.c_str(), -1, &labelFont, Gdiplus::RectF(labelX, labelY, labelW - Sf(62.0f), Sf(20.0f)), &sfNear, &darkBr);

    std::wstring valStr = FormatFloat1(value) + L" px";
    UiRect badgeRc = {labelX + labelW - Sf(58.0f), labelY + Sf(0.5f), Sf(58.0f), Sf(19.0f)};
    FillRoundRect(g, badgeRc, Sf(9.5f), active ? kColOrange : kColOrangeSoft);
    Gdiplus::StringFormat sfCenter;
    sfCenter.SetAlignment(Gdiplus::StringAlignmentCenter);
    sfCenter.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush badgeTxtBr(active ? kColWhite : kColOrangeText);
    g.DrawString(valStr.c_str(), -1, &badgeFont, Gdiplus::RectF(badgeRc.x, badgeRc.y, badgeRc.w, badgeRc.h), &sfCenter, &badgeTxtBr);

    FillRoundRect(g, trackRc, trackRc.h * 0.5f, kColTrackBg);

    float t = std::clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f);
    float fillW = std::max(trackRc.h, trackRc.w * t);
    if (t > 0.001f) {
        UiRect fillRc = {trackRc.x, trackRc.y, fillW, trackRc.h};
        FillRoundRect(g, fillRc, trackRc.h * 0.5f, kColOrange);
    }

    float cx = trackRc.x + trackRc.w * t;
    float cy = trackRc.y + trackRc.h * 0.5f;
    float r = active ? Sf(9.5f) : Sf(8.0f);

    if (active) {
        Gdiplus::SolidBrush haloBr(Gdiplus::Color(55, 242, 92, 25));
        g.FillEllipse(&haloBr, cx - r - Sf(3.0f), cy - r - Sf(3.0f), (r + Sf(3.0f)) * 2.0f, (r + Sf(3.0f)) * 2.0f);
    }
    Gdiplus::SolidBrush whiteBr(kColWhite);
    Gdiplus::Pen ringPen(kColOrange, Sf(2.5f));
    g.FillEllipse(&whiteBr, cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.DrawEllipse(&ringPen, cx - r, cy - r, r * 2.0f, r * 2.0f);
}

static void DrawSectionHeader(
    Gdiplus::Graphics& g,
    float x, float y,
    const std::wstring& num,
    const std::wstring& title,
    const Gdiplus::Font& numFont,
    const Gdiplus::Font& titleFont)
{
    Gdiplus::SolidBrush orangeBr(kColOrange);
    Gdiplus::SolidBrush secBr(kColSection);
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentNear);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    g.DrawString(num.c_str(), -1, &numFont, Gdiplus::RectF(x, y, Sf(24.0f), Sf(18.0f)), &sf, &orangeBr);
    g.DrawString(title.c_str(), -1, &titleFont, Gdiplus::RectF(x + Sf(23.0f), y, Sf(200.0f), Sf(18.0f)), &sf, &secBr);
}

static void PaintSidebar(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = std::max(1, static_cast<int>(rc.right - rc.left));
    int h = std::max(1, static_cast<int>(rc.bottom - rc.top));
    ComputePanelLayout(w, h);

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
        g.DrawLine(&divPen, static_cast<float>(w - 1), 0.0f, static_cast<float>(w - 1), static_cast<float>(h));

        // Bold, high-legibility Microsoft JhengHei (微軟正黑體) everywhere
        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::Font fBrand(&ff, Sf(18.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fTag(&ff, Sf(10.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBtnPrimary(&ff, Sf(14.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBtn(&ff, Sf(13.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fLabel(&ff, Sf(13.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fSecNum(&ff, Sf(12.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fSecTitle(&ff, Sf(12.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBadge(&ff, Sf(12.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fInfo(&ff, Sf(11.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        const auto& L = g_app.layout;
        const float pad = Sf(16.0f);
        const float cPad = Sf(12.0f);

        // 1. Brand header with mini pixel cat badge
        Gdiplus::StringFormat sfLeft;
        sfLeft.SetAlignment(Gdiplus::StringAlignmentNear);
        sfLeft.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::StringFormat sfCenter;
        sfCenter.SetAlignment(Gdiplus::StringAlignmentCenter);
        sfCenter.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::StringFormat sfRight;
        sfRight.SetAlignment(Gdiplus::StringAlignmentFar);
        sfRight.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        Gdiplus::SolidBrush darkBr(kColDark);
        Gdiplus::SolidBrush whiteBr(kColWhite);
        Gdiplus::SolidBrush orangeBr(kColOrange);

        float titleX = pad;
        if (g_app.catSprite) {
            UiRect miniBg = {pad, Sf(11.0f), Sf(24.0f), Sf(24.0f)};
            FillRoundRect(g, miniBg, Sf(7.0f), kColOrange);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.DrawImage(g_app.catSprite, miniBg.x + Sf(2.0f), miniBg.y + Sf(2.0f), Sf(20.0f), Sf(20.0f));
            titleX += Sf(30.0f);
        }

        g.DrawString(L"ID LineViewer", -1, &fBrand, Gdiplus::RectF(titleX, Sf(10.0f), Sf(148.0f), Sf(26.0f)), &sfLeft, &darkBr);

        UiRect occtBadge = {titleX + Sf(134.0f), Sf(14.0f), Sf(46.0f), Sf(19.0f)};
        FillRoundRect(g, occtBadge, Sf(9.5f), kColOrange);
        g.DrawString(L"OCCT", -1, &fTag, Gdiplus::RectF(occtBadge.x, occtBadge.y, occtBadge.w, occtBadge.h), &sfCenter, &whiteBr);

        // 2. Live Status / Walking Pixel Cat Progress Bar
        if (g_app.isLoading.load()) {
            double prog = std::clamp(g_app.loadProgress.load(std::memory_order_relaxed), 0.0, 1.0);
            int pct = static_cast<int>(std::lround(prog * 100.0));

            // Warm cream card with vibrant orange accent border
            FillRoundRect(g, L.statusPill, Sf(13.0f), kColCardBg);
            DrawRoundRectBorder(g, L.statusPill, Sf(13.0f), kColOrange, Sf(1.5f));

            // Top row: stage label on left + bold orange percentage on right
            g.DrawString(g_app.statusBadgeText.c_str(), -1, &fBadge,
                         Gdiplus::RectF(L.statusPill.x + Sf(10.0f), L.statusPill.y + Sf(2.0f),
                                        L.statusPill.w - Sf(58.0f), Sf(18.0f)),
                         &sfLeft, &darkBr);

            std::wstring pctStr = std::to_wstring(pct) + L"%";
            g.DrawString(pctStr.c_str(), -1, &fBadge,
                         Gdiplus::RectF(L.statusPill.x + L.statusPill.w - Sf(50.0f), L.statusPill.y + Sf(2.0f),
                                        Sf(40.0f), Sf(18.0f)),
                         &sfRight, &orangeBr);

            // Bottom row: smooth progress track + marching voxel pixel cat!
            const float trackX = L.statusPill.x + Sf(12.0f);
            const float trackW = L.statusPill.w - Sf(24.0f);
            const float trackY = L.statusPill.y + Sf(33.0f);
            const float trackH = Sf(7.0f);
            UiRect trackRc = {trackX, trackY, trackW, trackH};
            FillRoundRect(g, trackRc, trackH * 0.5f, kColTrackBg);

            const float fillW = std::max(trackH, static_cast<float>(trackW * prog));
            UiRect fillRc = {trackX, trackY, fillW, trackH};
            FillRoundRect(g, fillRc, trackH * 0.5f, kColOrange);

            // Cute tiny cream paw-step dots trailing behind the walking cat
            const float catCenterX = trackX + std::clamp(static_cast<float>(trackW * prog), Sf(10.0f), trackW - Sf(10.0f));
            Gdiplus::SolidBrush pawTrailBr(Gdiplus::Color(210, 255, 251, 245));
            for (float px = trackX + Sf(6.0f); px < catCenterX - Sf(12.0f); px += Sf(12.0f)) {
                g.FillEllipse(&pawTrailBr, px - Sf(1.5f), trackY + Sf(2.0f), Sf(3.0f), Sf(3.0f));
            }

            // Animated walking voxel cat right at the leading edge of progress!
            const double phase = static_cast<double>(g_app.loadAnimTick) * 0.85;
            const float walkSin = static_cast<float>(std::sin(phase));
            const float bounceY = -std::fabs(walkSin) * Sf(2.6f);
            const float tiltDeg = walkSin * 6.5f;
            const float legSwing = walkSin * Sf(3.2f);
            const float footBaseY = trackY + Sf(3.0f);

            // Draw two tiny alternating white+charcoal voxel legs underneath the cat
            Gdiplus::Pen legPen(kColDark, Sf(1.4f));
            auto drawLeg = [&](float lx, float liftY) {
                UiRect legRc = {lx - Sf(2.2f), footBaseY - Sf(5.0f) - liftY, Sf(4.4f), Sf(5.5f)};
                FillRoundRect(g, legRc, Sf(1.5f), kColWhite);
                DrawRoundRectBorder(g, legRc, Sf(1.5f), kColDark, Sf(1.3f));
            };
            float liftA = std::max(0.0f, walkSin) * Sf(2.2f);
            float liftB = std::max(0.0f, -walkSin) * Sf(2.2f);
            drawLeg(catCenterX - Sf(4.5f) - legSwing * 0.6f, liftA);
            drawLeg(catCenterX + Sf(3.5f) + legSwing * 0.6f, liftB);

            // Cute little animated pixel tail behind the cat
            {
                float tailWag = walkSin * Sf(2.5f);
                Gdiplus::Pen tailOutline(kColDark, Sf(3.4f));
                tailOutline.SetStartCap(Gdiplus::LineCapRound);
                tailOutline.SetEndCap(Gdiplus::LineCapRound);
                Gdiplus::Pen tailInner(kColWhite, Sf(1.5f));
                tailInner.SetStartCap(Gdiplus::LineCapRound);
                tailInner.SetEndCap(Gdiplus::LineCapRound);
                float tx1 = catCenterX - Sf(8.0f);
                float ty1 = footBaseY - Sf(6.0f) + bounceY * 0.5f;
                float tx2 = tx1 - Sf(5.5f);
                float ty2 = ty1 - Sf(4.5f) + tailWag;
                g.DrawLine(&tailOutline, tx1, ty1, tx2, ty2);
                g.DrawLine(&tailInner, tx1, ty1, tx2, ty2);
            }

            // Draw the exact chosen pixel cat head bobbing & tilting as it walks!
            if (g_app.catSprite) {
                const float catSz = Sf(22.0f);
                const float headCy = footBaseY - Sf(12.5f) + bounceY;
                Gdiplus::GraphicsState st = g.Save();
                g.TranslateTransform(catCenterX, headCy);
                g.RotateTransform(tiltDeg);
                g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                g.DrawImage(g_app.catSprite, -catSz * 0.5f, -catSz * 0.5f, catSz, catSz);
                g.Restore(st);
            }
        } else {
            FillRoundRect(g, L.statusPill, L.statusPill.h * 0.5f, g_app.statusBusy ? kColOrange : kColDark);
            float dotD = Sf(8.0f);
            Gdiplus::SolidBrush dotBr(g_app.statusBusy ? kColWhite : kColOrange);
            g.FillEllipse(&dotBr, L.statusPill.x + Sf(12.0f), L.statusPill.y + (L.statusPill.h - dotD) * 0.5f, dotD, dotD);
            g.DrawString(g_app.statusBadgeText.c_str(), -1, &fBadge,
                         Gdiplus::RectF(L.statusPill.x + Sf(26.0f), L.statusPill.y, L.statusPill.w - Sf(34.0f), L.statusPill.h),
                         &sfLeft, &whiteBr);
        }

        // 3. Action Buttons
        auto isHov = [](UiItemId id) { return g_app.hoverItem == id || g_app.pressedItem == id; };

        DrawPillButton(g, L.btnOpen, L"匯入 STEP / STP 檔案", fBtnPrimary,
                       isHov(UiItemId::BtnOpen) ? kColOrangeHover : kColOrange,
                       kColOrange, kColWhite, false);

        DrawPillButton(g, L.btnFit, L"找回模型 / 置中視角 (F)", fBtn,
                       isHov(UiItemId::BtnFit) ? kColOrangeSoft : kColCardBg,
                       isHov(UiItemId::BtnFit) ? kColOrange : kColCardBorder,
                       isHov(UiItemId::BtnFit) ? kColOrangeText : kColDark, true);

        auto drawViewPill = [&](const UiRect& r, UiItemId id, const std::wstring& txt) {
            bool hov = isHov(id);
            DrawPillButton(g, r, txt, fBtn,
                           hov ? kColOrange : kColCardBg,
                           hov ? kColOrange : kColCardBorder,
                           hov ? kColWhite : kColDark, !hov);
        };
        drawViewPill(L.btnIso,   UiItemId::BtnIso,   L"等角");
        drawViewPill(L.btnFront, UiItemId::BtnFront, L"前視");
        drawViewPill(L.btnRight, UiItemId::BtnRight, L"右視");
        drawViewPill(L.btnTop,   UiItemId::BtnTop,   L"俯視");

        // 4. Card 01: Line Weights
        FillRoundRect(g, L.cardWeights, Sf(16.0f), kColCardBg);
        DrawRoundRectBorder(g, L.cardWeights, Sf(16.0f), kColCardBorder, 1.2f);
        DrawSectionHeader(g, L.cardWeights.x + cPad, L.cardWeights.y + Sf(9.0f), L"01", L"線稿粗細（即時預覽）", fSecNum, fSecTitle);

        DrawCustomSlider(
            g, L.sliderOuterTrack,
            L.cardWeights.x + cPad, L.cardWeights.y + Sf(29.0f), L.cardWeights.w - cPad * 2.0f,
            L"最外圍輪廓 (Outer)", g_app.outerWidth, 0.0f, 12.0f,
            g_app.hoverItem == UiItemId::SliderOuter || g_app.draggingSlider == UiItemId::SliderOuter,
            fLabel, fBadge);

        DrawCustomSlider(
            g, L.sliderInnerTrack,
            L.cardWeights.x + cPad, L.cardWeights.y + Sf(79.0f), L.cardWeights.w - cPad * 2.0f,
            L"內部特徵線 (Inner)", g_app.innerWidth, 0.0f, 5.0f,
            g_app.hoverItem == UiItemId::SliderInner || g_app.draggingSlider == UiItemId::SliderInner,
            fLabel, fBadge);

        // 5. Card 02: Display Options
        FillRoundRect(g, L.cardDisplay, Sf(16.0f), kColCardBg);
        DrawRoundRectBorder(g, L.cardDisplay, Sf(16.0f), kColCardBorder, 1.2f);
        DrawSectionHeader(g, L.cardDisplay.x + cPad, L.cardDisplay.y + Sf(9.0f), L"02", L"顯示設定", fSecNum, fSecTitle);

        DrawToggleRow(g, L.toggleInnerHoles,  L"包含內部鏤空孔洞外框", g_app.includeInnerHoles,
                      g_app.hoverItem == UiItemId::ToggleInnerHoles, fLabel);
        DrawToggleRow(g, L.toggleHideTangent, L"隱藏平滑圓角相切邊", g_app.hideTangentEdges,
                      g_app.hoverItem == UiItemId::ToggleHideTangent, fLabel);
        DrawToggleRow(g, L.togglePerspective, L"透視投影 (Perspective)", g_app.usePerspective,
                      g_app.hoverItem == UiItemId::TogglePerspective, fLabel);

        // 6. Card 03: Export Options
        FillRoundRect(g, L.cardExport, Sf(16.0f), kColCardBg);
        DrawRoundRectBorder(g, L.cardExport, Sf(16.0f), kColCardBorder, 1.2f);
        DrawSectionHeader(g, L.cardExport.x + cPad, L.cardExport.y + Sf(9.0f), L"03", L"匯出 PNG", fSecNum, fSecTitle);

        DrawToggleRow(g, L.toggleTransparent, L"去背透明底匯出 PNG", g_app.transparentExport,
                      g_app.hoverItem == UiItemId::ToggleTransparent, fLabel);
        DrawToggleRow(g, L.toggleHighRes,     L"2x 高解析度匯出 PNG", g_app.highResExport,
                      g_app.hoverItem == UiItemId::ToggleHighRes, fLabel);

        DrawPillButton(g, L.btnExport, L"匯出 PNG 線稿圖", fBtnPrimary,
                       isHov(UiItemId::BtnExport) ? kColDarkHover : kColDark,
                       kColDark, kColWhite, false, true);

        // 7. Footer Model Info & Creo Controls Hint Card
        FillRoundRect(g, L.cardInfo, Sf(14.0f), kColFooterBg);
        Gdiplus::SolidBrush infoBr(kColInfoText);
        Gdiplus::StringFormat sfWrap;
        sfWrap.SetAlignment(Gdiplus::StringAlignmentNear);
        sfWrap.SetLineAlignment(Gdiplus::StringAlignmentNear);
        Gdiplus::RectF infoRc(
            L.cardInfo.x + Sf(10.0f), L.cardInfo.y + Sf(8.0f),
            L.cardInfo.w - Sf(20.0f), L.cardInfo.h - Sf(12.0f));
        g.DrawString(g_app.modelInfoText.c_str(), -1, &fInfo, infoRc, &sfWrap, &infoBr);
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static void UpdateSliderFromMouseX(UiItemId sliderId, float mx) {
    const auto& L = g_app.layout;
    if (sliderId == UiItemId::SliderOuter) {
        float t = std::clamp((mx - L.sliderOuterTrack.x) / std::max(1.0f, L.sliderOuterTrack.w), 0.0f, 1.0f);
        float newVal = std::round(t * 120.0f) / 10.0f;
        if (std::fabs(newVal - g_app.outerWidth) > 0.01f) {
            g_app.outerWidth = newVal;
            RecompositeFromCache(L"已套用｜外框 " + FormatFloat1(g_app.outerWidth) + L" px");
            RepaintPanelNow();
        }
    } else if (sliderId == UiItemId::SliderInner) {
        float t = std::clamp((mx - L.sliderInnerTrack.x) / std::max(1.0f, L.sliderInnerTrack.w), 0.0f, 1.0f);
        float newVal = std::round(t * 50.0f) / 10.0f;
        if (std::fabs(newVal - g_app.innerWidth) > 0.01f) {
            g_app.innerWidth = newVal;
            RecompositeFromCache(L"已套用｜內線 " + FormatFloat1(g_app.innerWidth) + L" px");
            RepaintPanelNow();
        }
    }
}

static void ExecutePanelClick(UiItemId item) {
    switch (item) {
        case UiItemId::BtnOpen:
            OpenStepDialog();
            break;
        case UiItemId::BtnFit:
            ResetAndFitView();
            break;
        case UiItemId::BtnIso:
            SetStandardView(V3d_XposYnegZpos);
            break;
        case UiItemId::BtnFront:
            SetStandardView(V3d_Yneg);
            break;
        case UiItemId::BtnRight:
            SetStandardView(V3d_Xpos);
            break;
        case UiItemId::BtnTop:
            SetStandardView(V3d_Zpos);
            break;
        case UiItemId::ToggleInnerHoles:
            g_app.includeInnerHoles = !g_app.includeInnerHoles;
            SetStatusBadge(true, L"正在更新輪廓範圍...", true);
            RecompositeFromCache(g_app.includeInnerHoles ? L"已完成｜含內部鏤空" : L"已完成｜純最外圍輪廓");
            RepaintPanelNow();
            break;
        case UiItemId::ToggleHideTangent:
            g_app.hideTangentEdges = !g_app.hideTangentEdges;
            RepaintPanelNow();
            ApplyShapeLineStyles(true, true);
            break;
        case UiItemId::TogglePerspective:
            g_app.usePerspective = !g_app.usePerspective;
            RepaintPanelNow();
            ApplyShapeLineStyles(false, true);
            break;
        case UiItemId::ToggleTransparent:
            g_app.transparentExport = !g_app.transparentExport;
            SetStatusBadge(false, g_app.transparentExport ? L"匯出設定｜去背透明底" : L"匯出設定｜純白底", true);
            break;
        case UiItemId::ToggleHighRes:
            g_app.highResExport = !g_app.highResExport;
            SetStatusBadge(false, g_app.highResExport ? L"匯出設定｜2x 高解析" : L"匯出設定｜1x 原始解析", true);
            break;
        case UiItemId::BtnExport:
            SaveScreenshotDialog();
            break;
        default:
            break;
    }
}

// -----------------------------------------------------------------------------
// Window Procedures
// -----------------------------------------------------------------------------

static LRESULT CALLBACK PanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintSidebar(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT) {
                bool interactive = (g_app.hoverItem != UiItemId::None || g_app.draggingSlider != UiItemId::None);
                SetCursor(LoadCursor(nullptr, interactive ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            if (!g_app.trackingMouse) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                g_app.trackingMouse = true;
            }
            float mx = static_cast<float>(GET_X_LPARAM(lParam));
            float my = static_cast<float>(GET_Y_LPARAM(lParam));

            if (g_app.draggingSlider != UiItemId::None) {
                UpdateSliderFromMouseX(g_app.draggingSlider, mx);
                return 0;
            }

            UiItemId hit = HitTestPanel(mx, my);
            if (hit != g_app.hoverItem) {
                g_app.hoverItem = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            g_app.trackingMouse = false;
            if (g_app.hoverItem != UiItemId::None) {
                g_app.hoverItem = UiItemId::None;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            float mx = static_cast<float>(GET_X_LPARAM(lParam));
            float my = static_cast<float>(GET_Y_LPARAM(lParam));
            UiItemId hit = HitTestPanel(mx, my);
            if (hit == UiItemId::SliderOuter || hit == UiItemId::SliderInner) {
                g_app.draggingSlider = hit;
                SetCapture(hwnd);
                UpdateSliderFromMouseX(hit, mx);
                return 0;
            }
            if (hit != UiItemId::None) {
                g_app.pressedItem = hit;
                SetCapture(hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            if (g_app.draggingSlider != UiItemId::None) {
                g_app.draggingSlider = UiItemId::None;
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (g_app.pressedItem != UiItemId::None) {
                float mx = static_cast<float>(GET_X_LPARAM(lParam));
                float my = static_cast<float>(GET_Y_LPARAM(lParam));
                UiItemId clicked = g_app.pressedItem;
                g_app.pressedItem = UiItemId::None;
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
                if (HitTestPanel(mx, my) == clicked) {
                    ExecutePanelClick(clicked);
                }
            }
            return 0;
        }
        case WM_CAPTURECHANGED: {
            g_app.draggingSlider = UiItemId::None;
            g_app.pressedItem = UiItemId::None;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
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
            StartNavInteraction(NavMode::Rotate, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_RBUTTONDOWN:
            StartNavInteraction(NavMode::Pan, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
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
            if (!g_app.view.IsNull()) g_app.view->Redraw();
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SIZE: {
            HideCompositeOverlay();
            if (!g_app.view.IsNull()) {
                g_app.view->MustBeResized();
                g_app.view->Redraw();
                ScheduleRecomposite(150);
            }
            return 0;
        }
        case WM_TIMER: {
            if (wParam == TIMER_RECOMPOSITE) {
                KillTimer(hwnd, TIMER_RECOMPOSITE);
                UpdateCompositeView();
                return 0;
            }
            break;
        }
        case WM_MBUTTONDOWN:
            HandleMiddleDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_LBUTTONDOWN:
            StartNavInteraction(NavMode::Rotate, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_RBUTTONDOWN:
            StartNavInteraction(NavMode::Pan, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_MBUTTONUP:
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
            FinishNavInteraction();
            return 0;
        case WM_CAPTURECHANGED: {
            if (g_app.navMode != NavMode::None) {
                g_app.navMode = NavMode::None;
                ScheduleRecomposite(80);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            int dx = x - g_app.lastX;
            int dy = y - g_app.lastY;
            if (g_app.navMode == NavMode::Rotate) {
                OrbitCameraAroundPivot(dx, dy);
                g_app.lastX = x;
                g_app.lastY = y;
            } else if (g_app.navMode == NavMode::Pan && !g_app.view.IsNull()) {
                g_app.view->Pan(dx, -dy);
                g_app.lastX = x;
                g_app.lastY = y;
            } else if (g_app.navMode == NavMode::Zoom && !g_app.view.IsNull()) {
                // Creo Ctrl + MMB smooth zoom: push up = zoom in, pull down = zoom out
                if (dy != 0) {
                    g_app.view->ZoomAtPoint(0, 0, 0, -dy);
                    g_app.view->Redraw();
                    g_app.lastX = x;
                    g_app.lastY = y;
                }
            }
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
            break;
        }
        case WM_STEP_LOADED: {
            KillTimer(hwnd, TIMER_LOAD_TICK);
            auto* res = reinterpret_cast<LoadedStepResult*>(wParam);
            if (res) {
                std::wostringstream oss;
                oss << L"模型：" << res->fileName << L" ("
                    << std::fixed << std::setprecision(1) << res->elapsedSec << L"s)\n"
                    << L"尺寸：" << std::setprecision(1)
                    << res->sizeX << L" × " << res->sizeY << L" × " << res->sizeZ << L"\n"
                    << L"中鍵：定點旋轉｜Shift+中鍵：平移\n"
                    << L"滾輪 / Ctrl+中鍵：縮放｜F：置中";
                DisplayShape(res->shape, res->center, oss.str());
                delete res;
            }
            return 0;
        }
        case WM_STEP_FAILED: {
            KillTimer(hwnd, TIMER_LOAD_TICK);
            auto* errPtr = reinterpret_cast<std::wstring*>(wParam);
            std::wstring errMsg = errPtr ? *errPtr : L"無法讀取此 STEP 檔案。";
            delete errPtr;
            SetStatusBadge(false, L"載入失敗", true);
            MessageBoxW(hwnd, errMsg.c_str(), L"STEP 載入錯誤", MB_OK | MB_ICONERROR);
            return 0;
        }
        case WM_SIZE: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int totalW = std::max(1, static_cast<int>(rc.right));
            int totalH = std::max(1, static_cast<int>(rc.bottom));
            int viewW = std::max(1, totalW - g_app.panelWidth);
            if (g_app.hwndPanel) {
                MoveWindow(g_app.hwndPanel, 0, 0, g_app.panelWidth, totalH, TRUE);
            }
            if (g_app.hwndViewGL) {
                MoveWindow(g_app.hwndViewGL, g_app.panelWidth, 0, viewW, totalH, TRUE);
            }
            if (g_app.hwndViewComp) {
                MoveWindow(g_app.hwndViewComp, g_app.panelWidth, 0, viewW, totalH, TRUE);
            }
            return 0;
        }
        case WM_DESTROY: {
            g_app.isClosing = true;
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    EnablePerMonitorDpiAwareness();
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    Gdiplus::GdiplusStartupInput gdipIn;
    Gdiplus::GdiplusStartup(&g_app.gdiplusToken, &gdipIn, nullptr);
    LoadEmbeddedCatSprite();

    g_app.dpiScale = QuerySystemDpiScale();
    g_app.panelWidth = Si(324.0f);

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

    RECT wa = {0, 0, 1440, 900};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int winW = std::min(Si(1360.0f), static_cast<int>(wa.right - wa.left - 36));
    int winH = std::min(Si(820.0f), static_cast<int>(wa.bottom - wa.top - 36));

    g_app.hwndMain = CreateWindowExW(
        0, L"IDLineViewerMain", L"ID LineViewer · 3D 線稿檢視器 (OpenCASCADE)",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, winW, winH,
        nullptr, nullptr, hInstance, nullptr);

    ApplyThemedTitleBar(g_app.hwndMain);
    DragAcceptFiles(g_app.hwndMain, TRUE);

    RECT rc;
    GetClientRect(g_app.hwndMain, &rc);
    int viewW = std::max(1, static_cast<int>(rc.right) - g_app.panelWidth);
    int viewH = std::max(1, static_cast<int>(rc.bottom));

    g_app.hwndPanel = CreateWindowExW(
        0, L"IDLineViewerPanel", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        0, 0, g_app.panelWidth, viewH,
        g_app.hwndMain, nullptr, hInstance, nullptr);

    g_app.hwndViewGL = CreateWindowExW(
        0, L"IDLineViewerOCCTView", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        g_app.panelWidth, 0, viewW, viewH,
        g_app.hwndMain, nullptr, hInstance, nullptr);

    g_app.hwndViewComp = CreateWindowExW(
        0, L"IDLineViewerCompositeView", L"",
        WS_CHILD | WS_CLIPSIBLINGS,
        g_app.panelWidth, 0, viewW, viewH,
        g_app.hwndMain, nullptr, hInstance, nullptr);
    SetWindowPos(g_app.hwndViewComp, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

    // Initialize OpenCASCADE OpenGL Engine
    g_app.displayConn = new Aspect_DisplayConnection();
    g_app.graphicDriver = new OpenGl_GraphicDriver(g_app.displayConn);
    g_app.viewer = new V3d_Viewer(g_app.graphicDriver);
    g_app.context = new AIS_InteractiveContext(g_app.viewer);
    g_app.view = g_app.viewer->CreateView();

    Handle(WNT_Window) wntWin = new WNT_Window(g_app.hwndViewGL);
    g_app.view->SetWindow(wntWin);
    if (!wntWin->IsMapped()) wntWin->Map();

    Quantity_Color whiteBg(kCanvasR / 255.0, kCanvasG / 255.0, kCanvasB / 255.0, Quantity_TOC_RGB);
    g_app.view->SetBackgroundColor(whiteBg);
    g_app.view->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);

    auto& rParams = g_app.view->ChangeRenderingParams();
    rParams.NbMsaaSamples = 4;
    rParams.LineFeather = 1.0f;
    g_app.view->MustBeResized();

    ShowWindow(g_app.hwndMain, nCmdShow);
    UpdateWindow(g_app.hwndMain);

    gp_Pnt demoCenter;
    TopoDS_Shape demo = BuildDefaultDemoShape(demoCenter);
    DisplayShape(demo, demoCenter,
                 L"模型：範例方塊（支援拖放 STEP）\n"
                 L"中鍵拖曳：以點擊處定點旋轉\n"
                 L"Shift+中鍵：平移｜滾輪/Ctrl+中鍵：縮放\n"
                 L"按 F：找回模型 / 置中視角");

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_KEYDOWN && msg.wParam == 'F' &&
            (GetKeyState(VK_CONTROL) >= 0) && (GetKeyState(VK_MENU) >= 0)) {
            ResetAndFitView();
            continue;
        }
        if (msg.message == WM_MOUSEWHEEL) {
            POINT pt = {GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam)};
            RECT viewRc;
            if (g_app.hwndViewGL && GetWindowRect(g_app.hwndViewGL, &viewRc) && PtInRect(&viewRc, pt)) {
                ScreenToClient(g_app.hwndViewGL, &pt);
                HandleViewMouseWheel(msg.wParam, pt.x, pt.y);
                continue;
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    FreeEmbeddedCatSprite();
    if (g_app.gdiplusToken) {
        Gdiplus::GdiplusShutdown(g_app.gdiplusToken);
    }
    CoUninitialize();
    return 0;
}
