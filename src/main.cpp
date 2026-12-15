#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <string>
#include <thread>
#include <atomic>

// OpenCASCADE Core & Visualization Headers
#include <Aspect_DisplayConnection.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <V3d_Viewer.hxx>
#include <V3d_View.hxx>
#include <AIS_InteractiveContext.hxx>
#include <AIS_Shape.hxx>
#include <WNT_Window.hxx>
#include <STEPControl_Reader.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <Prs3d_Drawer.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Prs3d_ShadingAspect.hxx>
#include <Graphic3d_MaterialAspect.hxx>
#include <Quantity_Color.hxx>

// Control IDs
#define ID_BTN_OPEN       1001
#define ID_BTN_FIT        1002
#define ID_BTN_SHOT       1003
#define ID_CHK_HLR        1004
#define ID_SLIDER_OUTER   1005
#define ID_SLIDER_INNER   1006
#define WM_STEP_LOADED    (WM_USER + 100)
#define WM_STEP_FAILED    (WM_USER + 101)

struct AppState {
    HWND hwndMain = nullptr;
    HWND hwndView = nullptr;
    HWND hwndStatus = nullptr;

    Handle(Aspect_DisplayConnection) displayConn;
    Handle(OpenGl_GraphicDriver) graphicDriver;
    Handle(V3d_Viewer) viewer;
    Handle(V3d_View) view;
    Handle(AIS_InteractiveContext) context;
    Handle(AIS_Shape) currentShape;

    float outerWidth = 4.0f;
    float innerWidth = 1.2f;
    bool useExactHLR = false;
    bool isRotating = false;
    bool isPanning = false;
    int lastX = 0;
    int lastY = 0;
    std::atomic<bool> isLoading{false};
};

static AppState g_app;

void ApplyLineStyles() {
    if (g_app.currentShape.IsNull() || g_app.context.IsNull()) return;

    Handle(Prs3d_Drawer) drawer = g_app.currentShape->Attributes();

    // 1. 內部特徵線 (直接讀取 STEP 原始 B-Rep 拓樸邊，不需從三角面猜測)
    drawer->SetFaceBoundaryDraw(Standard_True);
    drawer->SetFaceBoundaryAspect(
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, g_app.innerWidth)
    );

    // 2. 外輪廓線 (HLR 可見輪廓 / 線框粗細)
    drawer->SetSeenLineAspect(
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, g_app.outerWidth)
    );
    drawer->SetWireAspect(
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, g_app.outerWidth)
    );
    drawer->SetFreeBoundaryAspect(
        new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, g_app.outerWidth)
    );

    // 3. 白底遮蔽面 (Hidden Line Removal 視覺效果)
    Quantity_Color bgCol(0.96, 0.96, 0.95, Quantity_TOC_RGB);
    g_app.context->SetColor(g_app.currentShape, bgCol, Standard_False);

    g_app.view->SetComputedMode(g_app.useExactHLR ? Standard_True : Standard_False);
    g_app.context->Redisplay(g_app.currentShape, Standard_True);
    g_app.view->Redraw();
}

void DisplayShape(const TopoDS_Shape& shape, const std::wstring& label) {
    if (g_app.context.IsNull()) return;

    g_app.context->RemoveAll(Standard_False);
    g_app.currentShape = new AIS_Shape(shape);
    g_app.context->Display(g_app.currentShape, AIS_Shaded, 0, Standard_False);

    ApplyLineStyles();

    g_app.view->SetProj(V3d_XposYnegZpos);
    g_app.view->FitAll(0.05, Standard_True);
    g_app.view->Redraw();

    SetWindowTextW(g_app.hwndStatus, label.c_str());
}

void LoadStepAsync(std::wstring wpath) {
    if (g_app.isLoading.exchange(true)) return;
    SetWindowTextW(g_app.hwndStatus, L"正在背景使用 OCCT C++ 多執行緒解析 STEP...");

    std::thread([wpath]() {
        // 轉換路徑給 OCCT STEPControl_Reader
        int len = WideCharToMultiByte(CP_ACP, 0, wpath.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string path(len, '\0');
        WideCharToMultiByte(CP_ACP, 0, wpath.c_str(), -1, &path[0], len, nullptr, nullptr);

        STEPControl_Reader reader;
        IFSelect_ReturnStatus status = reader.ReadFile(path.c_str());
        if (status != IFSelect_RetDone) {
            g_app.isLoading = false;
            PostMessageW(g_app.hwndMain, WM_STEP_FAILED, 0, 0);
            return;
        }

        reader.TransferRoots();
        TopoDS_Shape* shapePtr = new TopoDS_Shape(reader.OneShape());

        // 關鍵優化：啟用 OCCT 原生多執行緒網格化 (theInParallel = Standard_True)
        // 大型 400MB+ STEP 檔使用 0.5 偏轉值可大幅加速並降低記憶體佔用
        BRepMesh_IncrementalMesh mesher(*shapePtr, 0.5, Standard_False, 0.5, Standard_True);
        mesher.Perform();

        g_app.isLoading = false;
        PostMessageW(g_app.hwndMain, WM_STEP_LOADED, reinterpret_cast<WPARAM>(shapePtr), 0);
    }).detach();
}

void OpenStepDialog() {
    wchar_t filename[MAX_PATH] = L"";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwndMain;
    ofn.lpstrFilter = L"STEP 檔案 (*.stp;*.step)\0*.stp;*.step\0所有檔案 (*.*)\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        LoadStepAsync(filename);
    }
}

void SaveScreenshotDialog() {
    if (g_app.view.IsNull()) return;
    wchar_t filename[MAX_PATH] = L"ID_LineArt_OCCT.png";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwndMain;
    ofn.lpstrFilter = L"PNG 圖片 (*.png)\0*.png\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"png";
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (GetSaveFileNameW(&ofn)) {
        int len = WideCharToMultiByte(CP_ACP, 0, filename, -1, nullptr, 0, nullptr, nullptr);
        std::string path(len, '\0');
        WideCharToMultiByte(CP_ACP, 0, filename, -1, &path[0], len, nullptr, nullptr);
        g_app.view->Dump(path.c_str());
        MessageBoxW(g_app.hwndMain, L"截圖已儲存完成！", L"ID LineViewer OCCT", MB_OK | MB_ICONINFORMATION);
    }
}

LRESULT CALLBACK ViewWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            if (!g_app.view.IsNull()) g_app.view->Redraw();
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SIZE: {
            if (!g_app.view.IsNull()) g_app.view->MustBeResized();
            return 0;
        }
        case WM_LBUTTONDOWN: {
            SetCapture(hwnd);
            g_app.isRotating = true;
            g_app.lastX = LOWORD(lParam);
            g_app.lastY = HIWORD(lParam);
            if (!g_app.view.IsNull()) g_app.view->StartRotation(g_app.lastX, g_app.lastY);
            return 0;
        }
        case WM_LBUTTONUP: {
            ReleaseCapture();
            g_app.isRotating = false;
            return 0;
        }
        case WM_RBUTTONDOWN: {
            SetCapture(hwnd);
            g_app.isPanning = true;
            g_app.lastX = LOWORD(lParam);
            g_app.lastY = HIWORD(lParam);
            return 0;
        }
        case WM_RBUTTONUP: {
            ReleaseCapture();
            g_app.isPanning = false;
            return 0;
        }
        case WM_MOUSEMOVE: {
            int x = (short)LOWORD(lParam);
            int y = (short)HIWORD(lParam);
            if (g_app.isRotating && !g_app.view.IsNull()) {
                g_app.view->Rotation(x, y);
            } else if (g_app.isPanning && !g_app.view.IsNull()) {
                g_app.view->Pan(x - g_app.lastX, g_app.lastY - y);
                g_app.lastX = x;
                g_app.lastY = y;
            }
            return 0;
        }
        case WM_MOUSEWHEEL: {
            if (!g_app.view.IsNull()) {
                int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                double factor = (delta > 0) ? 1.15 : 0.87;
                g_app.view->SetZoom(factor);
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == ID_BTN_OPEN) OpenStepDialog();
            else if (id == ID_BTN_FIT && !g_app.view.IsNull()) {
                g_app.view->FitAll(0.05, Standard_True);
                g_app.view->Redraw();
            }
            else if (id == ID_BTN_SHOT) SaveScreenshotDialog();
            else if (id == ID_CHK_HLR) {
                g_app.useExactHLR = (SendDlgItemMessageW(hwnd, ID_CHK_HLR, BM_GETCHECK, 0, 0) == BST_CHECKED);
                ApplyLineStyles();
            }
            return 0;
        }
        case WM_HSCROLL: {
            HWND slider = (HWND)lParam;
            int pos = (int)SendMessageW(slider, TBM_GETPOS, 0, 0);
            if (GetDlgCtrlID(slider) == ID_SLIDER_OUTER) {
                g_app.outerWidth = pos / 10.0f;
                ApplyLineStyles();
            } else if (GetDlgCtrlID(slider) == ID_SLIDER_INNER) {
                g_app.innerWidth = pos / 10.0f;
                ApplyLineStyles();
            }
            return 0;
        }
        case WM_KEYDOWN: {
            if (wParam == 'F' && !g_app.view.IsNull()) {
                g_app.view->FitAll(0.05, Standard_True);
                g_app.view->Redraw();
            }
            return 0;
        }
        case WM_STEP_LOADED: {
            TopoDS_Shape* shapePtr = reinterpret_cast<TopoDS_Shape*>(wParam);
            DisplayShape(*shapePtr, L"已載入 STEP 模型（按 F 隨時找回模型）");
            delete shapePtr;
            return 0;
        }
        case WM_STEP_FAILED: {
            SetWindowTextW(g_app.hwndStatus, L"載入失敗：無法解析此 STEP 檔案");
            MessageBoxW(hwnd, L"無法讀取此 STEP 檔案，請確認檔案路徑或格式是否完整。", L"錯誤", MB_OK | MB_ICONERROR);
            return 0;
        }
        case WM_SIZE: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            MoveWindow(g_app.hwndView, 260, 0, rc.right - 260, rc.bottom, TRUE);
            return 0;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    InitCommonControls();

    WNDCLASSW wcMain = {};
    wcMain.lpfnWndProc = MainWndProc;
    wcMain.hInstance = hInstance;
    wcMain.lpszClassName = L"IDLineViewerMain";
    wcMain.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcMain.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcMain);

    WNDCLASSW wcView = {};
    wcView.lpfnWndProc = ViewWndProc;
    wcView.hInstance = hInstance;
    wcView.lpszClassName = L"IDLineViewerOCCTView";
    wcView.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wcView);

    g_app.hwndMain = CreateWindowExW(
        0, L"IDLineViewerMain", L"ID 3D 線稿檢視器 (原生 C++ OpenCASCADE 核心)",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 820,
        nullptr, nullptr, hInstance, nullptr
    );

    // 左側原生控制面板
    CreateWindowW(L"BUTTON", L"匯入 STEP / STP 檔案", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                  16, 16, 228, 36, g_app.hwndMain, (HMENU)ID_BTN_OPEN, hInstance, nullptr);
    CreateWindowW(L"BUTTON", L"找回模型 / 重置視角 (F)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                  16, 62, 228, 36, g_app.hwndMain, (HMENU)ID_BTN_FIT, hInstance, nullptr);
    CreateWindowW(L"BUTTON", L"匯出 PNG 截圖", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                  16, 108, 228, 36, g_app.hwndMain, (HMENU)ID_BTN_SHOT, hInstance, nullptr);

    CreateWindowW(L"STATIC", L"外輪廓線粗細 (Outer)", WS_CHILD | WS_VISIBLE,
                  16, 162, 228, 20, g_app.hwndMain, nullptr, hInstance, nullptr);
    HWND sOuter = CreateWindowW(TRACKBAR_CLASSW, L"", WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
                  16, 184, 228, 30, g_app.hwndMain, (HMENU)ID_SLIDER_OUTER, hInstance, nullptr);
    SendMessageW(sOuter, TBM_SETRANGE, TRUE, MAKELONG(10, 100));
    SendMessageW(sOuter, TBM_SETPOS, TRUE, 40);

    CreateWindowW(L"STATIC", L"內部特徵線粗細 (Inner)", WS_CHILD | WS_VISIBLE,
                  16, 224, 228, 20, g_app.hwndMain, nullptr, hInstance, nullptr);
    HWND sInner = CreateWindowW(TRACKBAR_CLASSW, L"", WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS,
                  16, 246, 228, 30, g_app.hwndMain, (HMENU)ID_SLIDER_INNER, hInstance, nullptr);
    SendMessageW(sInner, TBM_SETRANGE, TRUE, MAKELONG(5, 50));
    SendMessageW(sInner, TBM_SETPOS, TRUE, 12);

    CreateWindowW(L"BUTTON", L"啟用精準 HLR 向量外輪廓 (靜止檢視)", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                  16, 290, 228, 28, g_app.hwndMain, (HMENU)ID_CHK_HLR, hInstance, nullptr);

    g_app.hwndStatus = CreateWindowW(L"STATIC", L"就緒：原生 OCCT C++ 引擎已啟動",
                  WS_CHILD | WS_VISIBLE, 16, 340, 228, 80, g_app.hwndMain, nullptr, hInstance, nullptr);

    // 右側 OCCT 3D 視窗
    RECT rc;
    GetClientRect(g_app.hwndMain, &rc);
    g_app.hwndView = CreateWindowExW(
        0, L"IDLineViewerOCCTView", L"", WS_CHILD | WS_VISIBLE,
        260, 0, rc.right - 260, rc.bottom, g_app.hwndMain, nullptr, hInstance, nullptr
    );

    // 初始化 OpenCASCADE OpenGL 引擎
    g_app.displayConn = new Aspect_DisplayConnection();
    g_app.graphicDriver = new OpenGl_GraphicDriver(g_app.displayConn);
    g_app.viewer = new V3d_Viewer(g_app.graphicDriver);
    g_app.viewer->SetDefaultLights();
    g_app.viewer->SetLightOn();

    g_app.context = new AIS_InteractiveContext(g_app.viewer);
    g_app.view = g_app.viewer->CreateView();
    Handle(WNT_Window) wntWin = new WNT_Window(g_app.hwndView);
    g_app.view->SetWindow(wntWin);
    if (!wntWin->IsMapped()) wntWin->Map();

    g_app.view->SetBackgroundColor(Quantity_Color(0.96, 0.96, 0.95, Quantity_TOC_RGB));
    g_app.view->MustBeResized();

    // 載入預設測試模型
    TopoDS_Shape box = BRepPrimAPI_MakeBox(100.0, 60.0, 40.0).Shape();
    DisplayShape(box, L"目前模型：OCCT 測試方塊（可匯入大型 STEP）");

    ShowWindow(g_app.hwndMain, nCmdShow);
    UpdateWindow(g_app.hwndMain);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
