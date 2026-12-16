#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shellapi.h>
#include <objbase.h>
#include <wincodec.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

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
#include <Graphic3d_TypeOfShadingModel.hxx>
#include <Image_Format.hxx>
#include <Image_PixMap.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <Prs3d_Drawer.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Prs3d_ShadingAspect.hxx>
#include <Quantity_Color.hxx>
#include <STEPControl_Reader.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <V3d_ImageDumpOptions.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>
#include <WNT_Window.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

// Control IDs
#define ID_BTN_OPEN          1001
#define ID_BTN_FIT           1002
#define ID_BTN_SHOT          1003
#define ID_BTN_VIEW_ISO      1004
#define ID_BTN_VIEW_FRONT    1005
#define ID_BTN_VIEW_RIGHT    1006
#define ID_BTN_VIEW_TOP      1007
#define ID_SLIDER_OUTER      1010
#define ID_SLIDER_INNER      1011
#define ID_CHK_OCCLUSION     1012
#define ID_CHK_HIDE_TANGENT  1013
#define ID_CHK_PERSPECTIVE   1014
#define ID_CHK_TRANSPARENT   1015
#define ID_CHK_HIGHRES       1016

#define WM_STEP_LOADED       (WM_USER + 100)
#define WM_STEP_FAILED       (WM_USER + 101)
#define WM_STEP_PROGRESS     (WM_USER + 102)

#define TIMER_RECOMPOSITE    2001

static constexpr uint8_t kPaperR = 250;
static constexpr uint8_t kPaperG = 250;
static constexpr uint8_t kPaperB = 248;

struct LoadedStepResult {
    TopoDS_Shape shape;
    std::wstring fileName;
    double elapsedSec = 0.0;
    double sizeX = 0.0;
    double sizeY = 0.0;
    double sizeZ = 0.0;
};

struct AppState {
    HWND hwndMain = nullptr;
    HWND hwndViewGL = nullptr;
    HWND hwndViewComp = nullptr;
    HWND hwndStatus = nullptr;
    HWND hwndLblOuter = nullptr;
    HWND hwndLblInner = nullptr;

    HFONT hFontUI = nullptr;
    HFONT hFontBold = nullptr;
    HBRUSH hBrushPanel = nullptr;
    int panelWidth = 290;
    float dpiScale = 1.0f;

    Handle(Aspect_DisplayConnection) displayConn;
    Handle(OpenGl_GraphicDriver) graphicDriver;
    Handle(V3d_Viewer) viewer;
    Handle(V3d_View) view;
    Handle(AIS_InteractiveContext) context;
    Handle(AIS_Shape) currentShape;

    float outerWidth = 3.5f;
    float innerWidth = 1.2f;
    bool enableOcclusion = true;
    bool hideTangentEdges = false;
    bool usePerspective = false;
    bool transparentExport = false;
    bool highResExport = true;

    bool isRotating = false;
    bool isPanning = false;
    int lastX = 0;
    int lastY = 0;

    std::atomic<bool> isLoading{false};
    std::atomic<bool> isClosing{false};

    // Cached offscreen buffers for instant Outer slider / Occlusion updates
    int compWidth = 0;
    int compHeight = 0;
    bool hasComposite = false;
    std::vector<uint8_t> cachedColorRGBA; // W * H * 4
    std::vector<float> cachedDepth;       // W * H
    std::vector<float> cachedOuterDist;   // W * H Euclidean distance to contour
    std::vector<uint8_t> cachedObjMask;   // W * H (0 or 1)
    bool cachedOcclusionFlag = true;
    std::vector<uint8_t> compBGRA;        // W * H * 4 top-down BGRA for GDI display
};

static AppState g_app;

// -----------------------------------------------------------------------------
// Helpers: DPI, UTF-8, Font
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

static float QuerySystemDpiScale() {
    HDC hdc = GetDC(nullptr);
    int dpiX = hdc ? GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc) ReleaseDC(nullptr, hdc);
    return std::max(1.0f, dpiX / 96.0f);
}

static int S(int px) {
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

static void UpdateSliderLabels() {
    if (g_app.hwndLblOuter) {
        std::wstring txt = L"外輪廓線粗細 (Outer): " + FormatFloat1(g_app.outerWidth) + L" px";
        SetWindowTextW(g_app.hwndLblOuter, txt.c_str());
    }
    if (g_app.hwndLblInner) {
        std::wstring txt = L"內部特徵線粗細 (Inner): " + FormatFloat1(g_app.innerWidth) + L" px";
        SetWindowTextW(g_app.hwndLblInner, txt.c_str());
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

static void ComputeContourDistanceField(
    int w, int h,
    const std::vector<float>& depth,
    bool enableOcclusion,
    std::vector<uint8_t>& outObjMask,
    std::vector<float>& outDist)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    outObjMask.assign(total, 0);

    constexpr float kBgDepth = 0.99995f;
    float zMin = 1.0f;
    float zMax = 0.0f;
    bool anyObj = false;

    for (size_t i = 0; i < total; ++i) {
        float d = depth[i];
        if (d < kBgDepth) {
            outObjMask[i] = 1;
            anyObj = true;
            if (d < zMin) zMin = d;
            if (d > zMax) zMax = d;
        }
    }

    constexpr float kInf = 1e9f;
    outDist.assign(total, kInf);
    if (!anyObj) return;

    const float zRange = std::max(zMax - zMin, 1e-4f);
    const float occAbsThresh = zRange * 0.032f;
    const float occBias = zRange * 0.008f;

    bool anySeed = false;
    for (int y = 0; y < h; ++y) {
        const size_t row = static_cast<size_t>(y) * w;
        for (int x = 0; x < w; ++x) {
            const size_t idx = row + x;
            if (!outObjMask[idx]) continue;

            // 1. Outer silhouette against background
            bool isSilhouette = false;
            if (x > 0 && !outObjMask[idx - 1]) isSilhouette = true;
            else if (x + 1 < w && !outObjMask[idx + 1]) isSilhouette = true;
            else if (y > 0 && !outObjMask[idx - w]) isSilhouette = true;
            else if (y + 1 < h && !outObjMask[idx + w]) isSilhouette = true;

            if (isSilhouette) {
                outDist[idx] = 0.0f;
                anySeed = true;
                continue;
            }

            // 2. Internal part-overlap occlusion contour (2nd-order depth discontinuity)
            if (enableOcclusion) {
                if (x >= 1 && x + 2 < w &&
                    outObjMask[idx - 1] && outObjMask[idx + 1] && outObjMask[idx + 2]) {
                    float d0 = std::fabs(depth[idx] - depth[idx - 1]);
                    float d1 = depth[idx + 1] - depth[idx];
                    float d2 = std::fabs(depth[idx + 2] - depth[idx + 1]);
                    float jump = std::fabs(d1);
                    float slope = std::max(d0, d2);
                    if (jump > occAbsThresh && jump > slope * 4.5f + occBias) {
                        size_t frontIdx = (d1 > 0.0f) ? idx : (idx + 1);
                        outDist[frontIdx] = 0.0f;
                        anySeed = true;
                    }
                }
                if (y >= 1 && y + 2 < h &&
                    outObjMask[idx - w] && outObjMask[idx + w] && outObjMask[idx + 2 * w]) {
                    float d0 = std::fabs(depth[idx] - depth[idx - w]);
                    float d1 = depth[idx + w] - depth[idx];
                    float d2 = std::fabs(depth[idx + 2 * w] - depth[idx + w]);
                    float jump = std::fabs(d1);
                    float slope = std::max(d0, d2);
                    if (jump > occAbsThresh && jump > slope * 4.5f + occBias) {
                        size_t frontIdx = (d1 > 0.0f) ? idx : (idx + w);
                        outDist[frontIdx] = 0.0f;
                        anySeed = true;
                    }
                }
            }
        }
    }

    if (!anySeed) return;

    // Separable 2-pass exact 2D EDT
    const int maxDim = std::max(w, h);
    std::vector<int> v(static_cast<size_t>(maxDim));
    std::vector<double> z(static_cast<size_t>(maxDim) + 1);
    std::vector<float> colIn(static_cast<size_t>(h));
    std::vector<float> colOut(static_cast<size_t>(h));
    std::vector<float> rowOut(static_cast<size_t>(w));

    // Pass 1: along columns
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            colIn[y] = outDist[static_cast<size_t>(y) * w + x];
        }
        EDT1D(colIn.data(), colOut.data(), h, v, z);
        for (int y = 0; y < h; ++y) {
            outDist[static_cast<size_t>(y) * w + x] = colOut[y];
        }
    }

    // Pass 2: along rows
    for (int y = 0; y < h; ++y) {
        float* rowPtr = outDist.data() + static_cast<size_t>(y) * w;
        EDT1D(rowPtr, rowOut.data(), w, v, z);
        for (int x = 0; x < w; ++x) {
            rowPtr[x] = std::sqrt(std::max(0.0f, rowOut[x]));
        }
    }
}

static void CompositeLineArtBGRA(
    int w, int h,
    const std::vector<uint8_t>& colorRGBA,
    const std::vector<uint8_t>& objMask,
    const std::vector<float>& outerDist,
    float outerWidthPx,
    bool transparentBg,
    std::vector<uint8_t>& outBGRA)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    outBGRA.resize(total * 4);

    const float paperLum = (0.299f * kPaperR + 0.587f * kPaperG + 0.114f * kPaperB);
    const bool drawOuter = (outerWidthPx > 0.05f) && (outerDist.size() == total);
    const float halfW = outerWidthPx * 0.5f;

    for (size_t i = 0; i < total; ++i) {
        const uint8_t r = colorRGBA[i * 4 + 0];
        const uint8_t g = colorRGBA[i * 4 + 1];
        const uint8_t b = colorRGBA[i * 4 + 2];

        // Extract anti-aliased B-Rep inner line coverage from unlit paper-white render
        float lum = 0.299f * r + 0.587f * g + 0.114f * b;
        float innerInk = std::clamp((paperLum - lum) / paperLum, 0.0f, 1.0f);

        // Extract anti-aliased outer/occlusion silhouette coverage from EDT
        float outerInk = 0.0f;
        if (drawOuter) {
            float d = outerDist[i];
            if (d < halfW + 1.0f) {
                outerInk = std::clamp(halfW + 0.5f - d, 0.0f, 1.0f);
            }
        }

        float ink = std::max(innerInk, outerInk);

        if (!transparentBg) {
            float inv = 1.0f - ink;
            outBGRA[i * 4 + 0] = static_cast<uint8_t>(std::lround(kPaperB * inv));
            outBGRA[i * 4 + 1] = static_cast<uint8_t>(std::lround(kPaperG * inv));
            outBGRA[i * 4 + 2] = static_cast<uint8_t>(std::lround(kPaperR * inv));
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
// OCCT Offscreen Capture + Composite Pipeline
// -----------------------------------------------------------------------------

static bool CaptureColorAndDepth(
    int w, int h,
    std::vector<uint8_t>& outRGBA,
    std::vector<float>& outDepth)
{
    if (g_app.view.IsNull() || w <= 2 || h <= 2) return false;

    // Pass 1: Color (MSAA 4x, pure paper-white unlit faces + black B-Rep inner edges)
    Image_PixMap colorImg;
    colorImg.SetTopDown(true);
    if (!colorImg.InitZero(Image_Format_RGBA, static_cast<size_t>(w), static_cast<size_t>(h))) {
        return false;
    }

    V3d_ImageDumpOptions optsColor;
    optsColor.Width = w;
    optsColor.Height = h;
    optsColor.BufferType = Graphic3d_BT_RGBA;
    optsColor.ToAdjustAspect = true;

    if (!g_app.view->ToPixMap(colorImg, optsColor)) {
        return false;
    }

    outRGBA.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
    for (int y = 0; y < h; ++y) {
        const uint8_t* srcRow = colorImg.Row(static_cast<size_t>(y));
        std::copy(srcRow, srcRow + static_cast<size_t>(w) * 4,
                  outRGBA.data() + static_cast<size_t>(y) * w * 4);
    }

    // Pass 2: Exact float32 Depth Buffer (disable MSAA temporarily for 100% GPU compatibility)
    auto& rParams = g_app.view->ChangeRenderingParams();
    int prevMsaa = rParams.NbMsaaSamples;
    rParams.NbMsaaSamples = 0;

    Image_PixMap depthImg;
    depthImg.SetTopDown(true);
    bool okDepth = depthImg.InitZero(Image_Format_GrayF, static_cast<size_t>(w), static_cast<size_t>(h));
    if (okDepth) {
        V3d_ImageDumpOptions optsDepth;
        optsDepth.Width = w;
        optsDepth.Height = h;
        optsDepth.BufferType = Graphic3d_BT_Depth;
        optsDepth.ToAdjustAspect = true;
        okDepth = g_app.view->ToPixMap(depthImg, optsDepth);
    }

    rParams.NbMsaaSamples = prevMsaa;

    outDepth.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
    if (okDepth) {
        for (int y = 0; y < h; ++y) {
            const float* srcRow = reinterpret_cast<const float*>(depthImg.Row(static_cast<size_t>(y)));
            std::copy(srcRow, srcRow + w, outDepth.data() + static_cast<size_t>(y) * w);
        }
    } else {
        std::fill(outDepth.begin(), outDepth.end(), 1.0f);
    }
    return true;
}

static void HideCompositeOverlay() {
    g_app.hasComposite = false;
    if (g_app.hwndViewComp && IsWindowVisible(g_app.hwndViewComp)) {
        ShowWindow(g_app.hwndViewComp, SW_HIDE);
    }
}

static void RecompositeFromCache() {
    if (g_app.compWidth <= 0 || g_app.compHeight <= 0 ||
        g_app.cachedColorRGBA.empty() || g_app.cachedDepth.empty()) {
        return;
    }

    if (g_app.cachedOuterDist.empty() || g_app.cachedOcclusionFlag != g_app.enableOcclusion) {
        ComputeContourDistanceField(
            g_app.compWidth, g_app.compHeight,
            g_app.cachedDepth, g_app.enableOcclusion,
            g_app.cachedObjMask, g_app.cachedOuterDist);
        g_app.cachedOcclusionFlag = g_app.enableOcclusion;
    }

    CompositeLineArtBGRA(
        g_app.compWidth, g_app.compHeight,
        g_app.cachedColorRGBA, g_app.cachedObjMask, g_app.cachedOuterDist,
        g_app.outerWidth, false, g_app.compBGRA);

    g_app.hasComposite = true;
    if (g_app.hwndViewComp) {
        if (!IsWindowVisible(g_app.hwndViewComp)) {
            ShowWindow(g_app.hwndViewComp, SW_SHOW);
        }
        InvalidateRect(g_app.hwndViewComp, nullptr, FALSE);
        UpdateWindow(g_app.hwndViewComp);
    }
}

static void UpdateCompositeView() {
    if (g_app.view.IsNull() || !g_app.hwndViewGL) return;
    if (g_app.isRotating || g_app.isPanning) return;

    RECT rc;
    GetClientRect(g_app.hwndViewGL, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 4 || h <= 4) return;

    if (!CaptureColorAndDepth(w, h, g_app.cachedColorRGBA, g_app.cachedDepth)) {
        HideCompositeOverlay();
        g_app.view->Redraw();
        return;
    }

    g_app.compWidth = w;
    g_app.compHeight = h;
    g_app.cachedOuterDist.clear(); // force EDT recompute for new camera/depth
    RecompositeFromCache();
}

static void ScheduleRecomposite(UINT delayMs = 150) {
    if (g_app.hwndViewGL) {
        SetTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE, delayMs, nullptr);
    }
}

// -----------------------------------------------------------------------------
// OCCT Shape & Style Management
// -----------------------------------------------------------------------------

static void ApplyShapeLineStyles(float innerWidthOverride = -1.0f, bool updateDisplay = true) {
    if (g_app.currentShape.IsNull() || g_app.context.IsNull()) return;

    const float effInner = (innerWidthOverride >= 0.0f) ? innerWidthOverride : g_app.innerWidth;
    Quantity_Color paperCol(kPaperR / 255.0, kPaperG / 255.0, kPaperB / 255.0, Quantity_TOC_RGB);

    Handle(Prs3d_Drawer) drawer = g_app.currentShape->Attributes();

    // 1. Unlit pure paper-white occlusion surface (never use context->SetColor which overrides lines!)
    drawer->SetupOwnShadingAspect();
    Handle(Prs3d_ShadingAspect) shAspect = drawer->ShadingAspect();
    if (!shAspect.IsNull() && !shAspect->Aspect().IsNull()) {
        shAspect->Aspect()->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);
        shAspect->Aspect()->SetInteriorColor(paperCol);
        shAspect->Aspect()->SetPolygonOffsets(Aspect_POM_Fill, 1.5f, 1.5f);
    }

    // 2. Crisp black B-Rep inner feature edges
    drawer->SetFaceBoundaryDraw(effInner > 0.05f ? Standard_True : Standard_False);
    drawer->SetFaceBoundaryUpperContinuity(g_app.hideTangentEdges ? GeomAbs_C0 : GeomAbs_C1);
    drawer->SetupOwnFaceBoundaryAspect();
    drawer->SetFaceBoundaryAspect(
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, std::max(0.5f, effInner)));

    // Keep wireframe / free boundary edges pure black as well
    drawer->SetWireAspect(
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, std::max(0.5f, effInner)));
    drawer->SetFreeBoundaryAspect(
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, std::max(0.5f, effInner)));
    drawer->SetUnFreeBoundaryAspect(
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, std::max(0.5f, effInner)));

    if (!g_app.view.IsNull()) {
        g_app.view->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);
        g_app.view->SetComputedMode(Standard_False);
        g_app.view->Camera()->SetProjectionType(
            g_app.usePerspective
                ? Graphic3d_Camera::Projection_Perspective
                : Graphic3d_Camera::Projection_Orthographic);
    }

    if (updateDisplay) {
        g_app.context->Redisplay(g_app.currentShape, Standard_False);
        g_app.view->Redraw();
        UpdateCompositeView();
    }
}

static void DisplayShape(const TopoDS_Shape& shape, const std::wstring& statusText) {
    if (g_app.context.IsNull() || g_app.view.IsNull()) return;

    HideCompositeOverlay();
    g_app.context->RemoveAll(Standard_False);
    g_app.currentShape = new AIS_Shape(shape);

    ApplyShapeLineStyles(-1.0f, false);
    g_app.context->Display(g_app.currentShape, AIS_Shaded, 0, Standard_False);

    g_app.view->SetProj(V3d_XposYnegZpos);
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll();
    g_app.view->Redraw();
    UpdateCompositeView();

    if (g_app.hwndStatus) {
        SetWindowTextW(g_app.hwndStatus, statusText.c_str());
    }
}

static TopoDS_Shape BuildDefaultDemoShape() {
    try {
        // Main body 100 x 60 x 36 centered in X/Y
        TopoDS_Shape body = BRepPrimAPI_MakeBox(gp_Pnt(-50.0, -30.0, 0.0), gp_Pnt(50.0, 30.0, 36.0)).Shape();

        // Fillet the 4 vertical corners (R = 10) to demonstrate curved silhouettes & tangent edges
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
        if (fil.IsDone()) {
            body = fil.Shape();
        }

        // Raised boss on the left to demonstrate internal occlusion contour
        TopoDS_Shape boss = BRepPrimAPI_MakeBox(gp_Pnt(-38.0, -18.0, 36.0), gp_Pnt(-4.0, 18.0, 54.0)).Shape();
        BRepAlgoAPI_Fuse fuser(body, boss);
        if (fuser.IsDone()) {
            body = fuser.Shape();
        }

        // Cylindrical through-hole on the right to demonstrate inner hole silhouette
        TopoDS_Shape cyl = BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(22.0, 0.0, -5.0), gp_Dir(0.0, 0.0, 1.0)), 13.0, 50.0).Shape();
        BRepAlgoAPI_Cut cutter(body, cyl);
        if (cutter.IsDone()) {
            body = cutter.Shape();
        }

        BRepMesh_IncrementalMesh mesher(body, 0.1, Standard_False, 0.25, Standard_True);
        mesher.Perform();
        return body;
    } catch (...) {
        return BRepPrimAPI_MakeBox(100.0, 60.0, 40.0).Shape();
    }
}

// -----------------------------------------------------------------------------
// Async STEP Loading (UTF-16 stream -> 100% Chinese path safe)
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

static void PostStatusText(const std::wstring& text) {
    if (g_app.isClosing.load() || !g_app.hwndMain) return;
    auto* msg = new std::wstring(text);
    if (!PostMessageW(g_app.hwndMain, WM_STEP_PROGRESS, reinterpret_cast<WPARAM>(msg), 0)) {
        delete msg;
    }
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
    SetWindowTextW(g_app.hwndStatus, L"正在背景讀取 STEP 檔案...");

    std::thread([wpath]() {
        auto t0 = std::chrono::steady_clock::now();
        std::filesystem::path fsPath(wpath);
        std::wstring fileName = fsPath.filename().wstring();

        try {
            // Open using native wide-char std::filesystem::path (handles all Chinese/Unicode paths)
            std::vector<char> ioBuf(4 * 1024 * 1024);
            std::ifstream file;
            file.rdbuf()->pubsetbuf(ioBuf.data(), static_cast<std::streamsize>(ioBuf.size()));
            file.open(fsPath, std::ios::binary);
            if (!file.is_open()) {
                g_app.isLoading = false;
                PostFailMessage(L"無法開啟檔案（請確認檔案存在且未被其他程式鎖定）：\n" + wpath);
                return;
            }

            std::string utf8Name = WideToUtf8(fileName);
            STEPControl_Reader reader;
            IFSelect_ReturnStatus status = reader.ReadStream(utf8Name.c_str(), file);
            file.close();

            if (status != IFSelect_RetDone) {
                g_app.isLoading = false;
                PostFailMessage(L"STEP 解析失敗 [" + StatusToString(status) + L"]：\n" + fileName);
                return;
            }

            PostStatusText(L"正在轉換幾何拓樸 (B-Rep)...");
            reader.TransferRoots();
            TopoDS_Shape shape = reader.OneShape();
            if (shape.IsNull()) {
                g_app.isLoading = false;
                PostFailMessage(L"此 STEP 檔未包含可顯示的 3D 幾何實體：\n" + fileName);
                return;
            }

            // Adaptive meshing deflection based on bounding box size
            Bnd_Box bbox;
            BRepBndLib::Add(shape, bbox);
            double x1 = 0, y1 = 0, z1 = 0, x2 = 0, y2 = 0, z2 = 0;
            double linDefl = 0.25;
            if (!bbox.IsVoid()) {
                bbox.Get(x1, y1, z1, x2, y2, z2);
                double dx = x2 - x1, dy = y2 - y1, dz = z2 - z1;
                double diag = std::sqrt(dx * dx + dy * dy + dz * dz);
                if (diag > 1e-6) {
                    linDefl = std::clamp(diag * 0.0015, 0.02, 2.0);
                }
            }

            PostStatusText(L"正在多執行緒建立高精度網格...");
            BRepMesh_IncrementalMesh mesher(shape, linDefl, Standard_False, 0.5, Standard_True);
            mesher.Perform();

            auto t1 = std::chrono::steady_clock::now();
            double sec = std::chrono::duration<double>(t1 - t0).count();

            auto* res = new LoadedStepResult();
            res->shape = shape;
            res->fileName = fileName;
            res->elapsedSec = sec;
            res->sizeX = x2 - x1;
            res->sizeY = y2 - y1;
            res->sizeZ = z2 - z1;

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
    // Cap max dimension at 4096 to avoid exceeding GPU FBO limits
    if (baseW * scale > 4096.0f) scale = 4096.0f / static_cast<float>(baseW);
    if (baseH * scale > 4096.0f) scale = std::min(scale, 4096.0f / static_cast<float>(baseH));
    scale = std::max(1.0f, scale);

    int expW = static_cast<int>(std::lround(baseW * scale));
    int expH = static_cast<int>(std::lround(baseH * scale));

    SetWindowTextW(g_app.hwndStatus, L"正在算圖並匯出高畫質 PNG 線稿...");

    // Temporarily scale inner B-Rep line width so proportions stay identical at 2x resolution
    if (scale > 1.01f && !g_app.currentShape.IsNull()) {
        ApplyShapeLineStyles(g_app.innerWidth * scale, false);
        g_app.context->Redisplay(g_app.currentShape, Standard_False);
    }

    std::vector<uint8_t> expRGBA;
    std::vector<float> expDepth;
    bool okCap = CaptureColorAndDepth(expW, expH, expRGBA, expDepth);

    // Restore normal inner line width
    if (scale > 1.01f && !g_app.currentShape.IsNull()) {
        ApplyShapeLineStyles(g_app.innerWidth, false);
        g_app.context->Redisplay(g_app.currentShape, Standard_False);
    }

    if (!okCap) {
        SetWindowTextW(g_app.hwndStatus, L"匯出失敗：無法擷取 OpenGL 畫面");
        MessageBoxW(g_app.hwndMain, L"無法擷取 3D 畫面（請嘗試取消勾選 2x 高解析度後再試）。",
                    L"匯出失敗", MB_OK | MB_ICONERROR);
        return;
    }

    std::vector<uint8_t> expMask;
    std::vector<float> expDist;
    ComputeContourDistanceField(expW, expH, expDepth, g_app.enableOcclusion, expMask, expDist);

    std::vector<uint8_t> expBGRA;
    CompositeLineArtBGRA(
        expW, expH, expRGBA, expMask, expDist,
        g_app.outerWidth * scale, g_app.transparentExport, expBGRA);

    bool okSave = SaveBGRAtoPNG(filename, expW, expH, expBGRA.data());
    if (okSave) {
        std::wostringstream oss;
        oss << L"已匯出 PNG (" << expW << L"×" << expH << L")："
            << std::filesystem::path(filename).filename().wstring();
        SetWindowTextW(g_app.hwndStatus, oss.str().c_str());
        MessageBoxW(g_app.hwndMain, oss.str().c_str(), L"ID LineViewer OCCT", MB_OK | MB_ICONINFORMATION);
    } else {
        SetWindowTextW(g_app.hwndStatus, L"匯出失敗：無法寫入 PNG 檔案");
        MessageBoxW(g_app.hwndMain, L"寫入 PNG 檔案失敗，請確認目標資料夾有寫入權限。",
                    L"匯出失敗", MB_OK | MB_ICONERROR);
    }
}

// -----------------------------------------------------------------------------
// View Navigation Helpers
// -----------------------------------------------------------------------------

static void ResetAndFitView(bool resetIso = false) {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    if (resetIso) {
        g_app.view->SetProj(V3d_XposYnegZpos);
    }
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll();
    g_app.view->Redraw();
    UpdateCompositeView();
}

static void SetStandardView(V3d_TypeOfOrientation orient) {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    g_app.view->SetProj(orient);
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll();
    g_app.view->Redraw();
    UpdateCompositeView();
}

static void HandleViewMouseWheel(WPARAM wParam) {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    double factor = (delta > 0) ? 1.15 : 0.87;
    g_app.view->SetZoom(factor, Standard_True);
    g_app.view->ZFitAll();
    g_app.view->Redraw();
    ScheduleRecomposite(160);
}

static void BeginRotate(int x, int y) {
    if (g_app.view.IsNull()) return;
    KillTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE);
    HideCompositeOverlay();
    SetFocus(g_app.hwndViewGL);
    SetCapture(g_app.hwndViewGL);
    g_app.isRotating = true;
    g_app.lastX = x;
    g_app.lastY = y;
    g_app.view->StartRotation(x, y);
    g_app.view->Redraw();
}

static void BeginPan(int x, int y) {
    if (g_app.view.IsNull()) return;
    KillTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE);
    HideCompositeOverlay();
    SetFocus(g_app.hwndViewGL);
    SetCapture(g_app.hwndViewGL);
    g_app.isPanning = true;
    g_app.lastX = x;
    g_app.lastY = y;
    g_app.view->Redraw();
}

// -----------------------------------------------------------------------------
// Window Procedures
// -----------------------------------------------------------------------------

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
                bmi.bmiHeader.biHeight = -g_app.compHeight; // top-down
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
        case WM_LBUTTONDOWN:
            BeginRotate(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            BeginPan(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_MOUSEWHEEL:
            HandleViewMouseWheel(wParam);
            return 0;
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
        case WM_LBUTTONDOWN:
            BeginRotate(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_LBUTTONUP: {
            if (g_app.isRotating) {
                ReleaseCapture();
                g_app.isRotating = false;
                if (!g_app.view.IsNull()) g_app.view->ZFitAll();
                UpdateCompositeView();
            }
            return 0;
        }
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            BeginPan(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_RBUTTONUP:
        case WM_MBUTTONUP: {
            if (g_app.isPanning) {
                ReleaseCapture();
                g_app.isPanning = false;
                UpdateCompositeView();
            }
            return 0;
        }
        case WM_CAPTURECHANGED: {
            if (g_app.isRotating || g_app.isPanning) {
                g_app.isRotating = false;
                g_app.isPanning = false;
                ScheduleRecomposite(80);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            if (g_app.isRotating && !g_app.view.IsNull()) {
                g_app.view->Rotation(x, y);
            } else if (g_app.isPanning && !g_app.view.IsNull()) {
                g_app.view->Pan(x - g_app.lastX, g_app.lastY - y);
                g_app.lastX = x;
                g_app.lastY = y;
            }
            return 0;
        }
        case WM_MOUSEWHEEL:
            HandleViewMouseWheel(wParam);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(32, 34, 38));
            return reinterpret_cast<LRESULT>(g_app.hBrushPanel);
        }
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
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == ID_BTN_OPEN) {
                OpenStepDialog();
            } else if (id == ID_BTN_FIT) {
                ResetAndFitView(false);
            } else if (id == ID_BTN_SHOT) {
                SaveScreenshotDialog();
            } else if (id == ID_BTN_VIEW_ISO) {
                SetStandardView(V3d_XposYnegZpos);
            } else if (id == ID_BTN_VIEW_FRONT) {
                SetStandardView(V3d_Yneg);
            } else if (id == ID_BTN_VIEW_RIGHT) {
                SetStandardView(V3d_Xpos);
            } else if (id == ID_BTN_VIEW_TOP) {
                SetStandardView(V3d_Zpos);
            } else if (id == ID_CHK_OCCLUSION) {
                g_app.enableOcclusion =
                    (SendDlgItemMessageW(hwnd, ID_CHK_OCCLUSION, BM_GETCHECK, 0, 0) == BST_CHECKED);
                RecompositeFromCache();
            } else if (id == ID_CHK_HIDE_TANGENT) {
                g_app.hideTangentEdges =
                    (SendDlgItemMessageW(hwnd, ID_CHK_HIDE_TANGENT, BM_GETCHECK, 0, 0) == BST_CHECKED);
                ApplyShapeLineStyles(-1.0f, true);
            } else if (id == ID_CHK_PERSPECTIVE) {
                g_app.usePerspective =
                    (SendDlgItemMessageW(hwnd, ID_CHK_PERSPECTIVE, BM_GETCHECK, 0, 0) == BST_CHECKED);
                ApplyShapeLineStyles(-1.0f, true);
            } else if (id == ID_CHK_TRANSPARENT) {
                g_app.transparentExport =
                    (SendDlgItemMessageW(hwnd, ID_CHK_TRANSPARENT, BM_GETCHECK, 0, 0) == BST_CHECKED);
            } else if (id == ID_CHK_HIGHRES) {
                g_app.highResExport =
                    (SendDlgItemMessageW(hwnd, ID_CHK_HIGHRES, BM_GETCHECK, 0, 0) == BST_CHECKED);
            }
            return 0;
        }
        case WM_HSCROLL: {
            HWND slider = reinterpret_cast<HWND>(lParam);
            int code = LOWORD(wParam);
            int ctrlId = GetDlgCtrlID(slider);
            int pos = static_cast<int>(SendMessageW(slider, TBM_GETPOS, 0, 0));

            if (ctrlId == ID_SLIDER_OUTER) {
                g_app.outerWidth = pos / 10.0f;
                UpdateSliderLabels();
                // Instant 2ms recomposite from cached EDT - silky smooth even on 400MB models!
                RecompositeFromCache();
            } else if (ctrlId == ID_SLIDER_INNER) {
                g_app.innerWidth = pos / 10.0f;
                UpdateSliderLabels();
                // Update OCCT B-Rep edge width on release/step (avoids freezing large STEP models while dragging)
                if (code == TB_ENDTRACK || code == TB_PAGEUP || code == TB_PAGEDOWN ||
                    code == TB_LINEUP || code == TB_LINEDOWN || code == TB_THUMBPOSITION) {
                    ApplyShapeLineStyles(-1.0f, true);
                }
            }
            return 0;
        }
        case WM_STEP_PROGRESS: {
            auto* textPtr = reinterpret_cast<std::wstring*>(wParam);
            if (textPtr) {
                if (g_app.hwndStatus) SetWindowTextW(g_app.hwndStatus, textPtr->c_str());
                delete textPtr;
            }
            return 0;
        }
        case WM_STEP_LOADED: {
            auto* res = reinterpret_cast<LoadedStepResult*>(wParam);
            if (res) {
                std::wostringstream oss;
                oss << L"已載入：" << res->fileName << L"\r\n"
                    << L"耗時：" << std::fixed << std::setprecision(1) << res->elapsedSec << L" 秒\r\n"
                    << L"尺寸：" << std::setprecision(1)
                    << res->sizeX << L" × " << res->sizeY << L" × " << res->sizeZ << L"\r\n"
                    << L"左鍵旋轉｜右/中鍵平移｜滾輪縮放｜按 F 置中";
                DisplayShape(res->shape, oss.str());
                delete res;
            }
            return 0;
        }
        case WM_STEP_FAILED: {
            auto* errPtr = reinterpret_cast<std::wstring*>(wParam);
            std::wstring errMsg = errPtr ? *errPtr : L"無法讀取此 STEP 檔案。";
            delete errPtr;
            if (g_app.hwndStatus) SetWindowTextW(g_app.hwndStatus, L"載入失敗：無法解析此 STEP 檔案");
            MessageBoxW(hwnd, errMsg.c_str(), L"STEP 載入錯誤", MB_OK | MB_ICONERROR);
            return 0;
        }
        case WM_SIZE: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int viewW = std::max(1, static_cast<int>(rc.right) - g_app.panelWidth);
            int viewH = std::max(1, static_cast<int>(rc.bottom));
            if (g_app.hwndViewGL) {
                MoveWindow(g_app.hwndViewGL, g_app.panelWidth, 0, viewW, viewH, TRUE);
            }
            if (g_app.hwndViewComp) {
                MoveWindow(g_app.hwndViewComp, g_app.panelWidth, 0, viewW, viewH, TRUE);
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

static HWND MakeControl(
    const wchar_t* cls, const wchar_t* text, DWORD style,
    int x, int y, int w, int h, HWND parent, int id, HINSTANCE hInst, HFONT font)
{
    HWND ctrl = CreateWindowW(
        cls, text, WS_CHILD | WS_VISIBLE | style,
        S(x), S(y), S(w), S(h),
        parent, id ? reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)) : nullptr,
        hInst, nullptr);
    if (ctrl && font) {
        SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
    return ctrl;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    EnablePerMonitorDpiAwareness();
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    g_app.dpiScale = QuerySystemDpiScale();
    g_app.panelWidth = S(290);
    g_app.hBrushPanel = CreateSolidBrush(RGB(245, 246, 248));

    int fontHeight = -static_cast<int>(std::lround(13.0f * g_app.dpiScale));
    g_app.hFontUI = CreateFontW(
        fontHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");
    g_app.hFontBold = CreateFontW(
        fontHeight, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei UI");

    WNDCLASSW wcMain = {};
    wcMain.lpfnWndProc = MainWndProc;
    wcMain.hInstance = hInstance;
    wcMain.lpszClassName = L"IDLineViewerMain";
    wcMain.hbrBackground = g_app.hBrushPanel;
    wcMain.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcMain);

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

    g_app.hwndMain = CreateWindowExW(
        0, L"IDLineViewerMain", L"ID 3D 線稿檢視器 (OpenCASCADE 原生引擎)",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, S(1320), S(840),
        nullptr, nullptr, hInstance, nullptr);

    DragAcceptFiles(g_app.hwndMain, TRUE);

    // Left Control Panel (290 logical px wide)
    const int px = 16;
    const int pw = 258;
    int y = 16;

    MakeControl(L"BUTTON", L"匯入 STEP / STP 檔案 (支援拖放)", BS_PUSHBUTTON,
                px, y, pw, 36, g_app.hwndMain, ID_BTN_OPEN, hInstance, g_app.hFontBold);
    y += 44;

    MakeControl(L"BUTTON", L"找回模型 / 置中視角 (F)", BS_PUSHBUTTON,
                px, y, pw, 32, g_app.hwndMain, ID_BTN_FIT, hInstance, g_app.hFontUI);
    y += 40;

    // Quick standard view buttons (Isometric / Front / Right / Top)
    const int bw = 61;
    const int gap = 4;
    MakeControl(L"BUTTON", L"等角", BS_PUSHBUTTON, px + (bw + gap) * 0, y, bw, 28,
                g_app.hwndMain, ID_BTN_VIEW_ISO, hInstance, g_app.hFontUI);
    MakeControl(L"BUTTON", L"前視", BS_PUSHBUTTON, px + (bw + gap) * 1, y, bw, 28,
                g_app.hwndMain, ID_BTN_VIEW_FRONT, hInstance, g_app.hFontUI);
    MakeControl(L"BUTTON", L"右視", BS_PUSHBUTTON, px + (bw + gap) * 2, y, bw, 28,
                g_app.hwndMain, ID_BTN_VIEW_RIGHT, hInstance, g_app.hFontUI);
    MakeControl(L"BUTTON", L"俯視", BS_PUSHBUTTON, px + (bw + gap) * 3, y, bw, 28,
                g_app.hwndMain, ID_BTN_VIEW_TOP, hInstance, g_app.hFontUI);
    y += 42;

    // Outer silhouette width slider
    g_app.hwndLblOuter = MakeControl(L"STATIC", L"", 0,
                                     px, y, pw, 20, g_app.hwndMain, 0, hInstance, g_app.hFontBold);
    y += 22;
    HWND sOuter = MakeControl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS,
                              px, y, pw, 28, g_app.hwndMain, ID_SLIDER_OUTER, hInstance, g_app.hFontUI);
    SendMessageW(sOuter, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(sOuter, TBM_SETPOS, TRUE, static_cast<LPARAM>(std::lround(g_app.outerWidth * 10.0f)));
    y += 38;

    // Inner B-Rep feature width slider
    g_app.hwndLblInner = MakeControl(L"STATIC", L"", 0,
                                     px, y, pw, 20, g_app.hwndMain, 0, hInstance, g_app.hFontBold);
    y += 22;
    HWND sInner = MakeControl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS,
                              px, y, pw, 28, g_app.hwndMain, ID_SLIDER_INNER, hInstance, g_app.hFontUI);
    SendMessageW(sInner, TBM_SETRANGE, TRUE, MAKELONG(0, 50));
    SendMessageW(sInner, TBM_SETPOS, TRUE, static_cast<LPARAM>(std::lround(g_app.innerWidth * 10.0f)));
    y += 42;

    // Line-art style options
    HWND chkOcc = MakeControl(L"BUTTON", L"加粗前後遮擋輪廓 (Occlusion)", BS_AUTOCHECKBOX,
                              px, y, pw, 24, g_app.hwndMain, ID_CHK_OCCLUSION, hInstance, g_app.hFontUI);
    SendMessageW(chkOcc, BM_SETCHECK, g_app.enableOcclusion ? BST_CHECKED : BST_UNCHECKED, 0);
    y += 28;

    HWND chkTan = MakeControl(L"BUTTON", L"隱藏平滑圓角相切邊 (簡潔線稿)", BS_AUTOCHECKBOX,
                              px, y, pw, 24, g_app.hwndMain, ID_CHK_HIDE_TANGENT, hInstance, g_app.hFontUI);
    SendMessageW(chkTan, BM_SETCHECK, g_app.hideTangentEdges ? BST_CHECKED : BST_UNCHECKED, 0);
    y += 28;

    HWND chkPersp = MakeControl(L"BUTTON", L"透視投影 (Perspective)", BS_AUTOCHECKBOX,
                                px, y, pw, 24, g_app.hwndMain, ID_CHK_PERSPECTIVE, hInstance, g_app.hFontUI);
    SendMessageW(chkPersp, BM_SETCHECK, g_app.usePerspective ? BST_CHECKED : BST_UNCHECKED, 0);
    y += 38;

    // Export options
    HWND chkTrans = MakeControl(L"BUTTON", L"去背透明底匯出 PNG", BS_AUTOCHECKBOX,
                                px, y, pw, 24, g_app.hwndMain, ID_CHK_TRANSPARENT, hInstance, g_app.hFontUI);
    SendMessageW(chkTrans, BM_SETCHECK, g_app.transparentExport ? BST_CHECKED : BST_UNCHECKED, 0);
    y += 28;

    HWND chkHiRes = MakeControl(L"BUTTON", L"2x 高解析度匯出 PNG", BS_AUTOCHECKBOX,
                                px, y, pw, 24, g_app.hwndMain, ID_CHK_HIGHRES, hInstance, g_app.hFontUI);
    SendMessageW(chkHiRes, BM_SETCHECK, g_app.highResExport ? BST_CHECKED : BST_UNCHECKED, 0);
    y += 34;

    MakeControl(L"BUTTON", L"匯出 PNG 線稿圖", BS_PUSHBUTTON,
                px, y, pw, 36, g_app.hwndMain, ID_BTN_SHOT, hInstance, g_app.hFontBold);
    y += 50;

    g_app.hwndStatus = MakeControl(
        L"STATIC", L"就緒：可直接拖放 STEP / STP 檔進視窗",
        SS_LEFT, px, y, pw, 140, g_app.hwndMain, 0, hInstance, g_app.hFontUI);

    UpdateSliderLabels();

    // Right 3D Viewports: live OpenGL window + sibling GDI composite overlay on top
    RECT rc;
    GetClientRect(g_app.hwndMain, &rc);
    int viewW = std::max(1, static_cast<int>(rc.right) - g_app.panelWidth);
    int viewH = std::max(1, static_cast<int>(rc.bottom));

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

    Quantity_Color paperCol(kPaperR / 255.0, kPaperG / 255.0, kPaperB / 255.0, Quantity_TOC_RGB);
    g_app.view->SetBackgroundColor(paperCol);
    g_app.view->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);

    auto& rParams = g_app.view->ChangeRenderingParams();
    rParams.NbMsaaSamples = 4;
    rParams.LineFeather = 1.0f;
    g_app.view->MustBeResized();

    ShowWindow(g_app.hwndMain, nCmdShow);
    UpdateWindow(g_app.hwndMain);

    // Load startup ID demo model (rounded block + boss + through-hole)
    TopoDS_Shape demo = BuildDefaultDemoShape();
    DisplayShape(demo, L"範例模型（圓角＋凸台＋穿孔）\r\n可直接拖放 STEP / STP 檔進視窗\r\n左鍵旋轉｜右/中鍵平移｜滾輪縮放｜按 F 置中");

    // Message loop with global 'F' shortcut and hover mouse-wheel routing to 3D view
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_KEYDOWN && msg.wParam == 'F' &&
            (GetKeyState(VK_CONTROL) >= 0) && (GetKeyState(VK_MENU) >= 0)) {
            ResetAndFitView(false);
            continue;
        }
        if (msg.message == WM_MOUSEWHEEL) {
            POINT pt = {GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam)};
            RECT viewRc;
            if (g_app.hwndViewGL && GetWindowRect(g_app.hwndViewGL, &viewRc) && PtInRect(&viewRc, pt)) {
                HandleViewMouseWheel(msg.wParam);
                continue;
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_app.hFontUI) DeleteObject(g_app.hFontUI);
    if (g_app.hFontBold) DeleteObject(g_app.hFontBold);
    if (g_app.hBrushPanel) DeleteObject(g_app.hBrushPanel);
    CoUninitialize();
    return 0;
}
