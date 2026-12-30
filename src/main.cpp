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
#include <cstdlib>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Gdiplus {
using std::max;
using std::min;
} // namespace Gdiplus
#include <gdiplus.h>

#include "cat_sprite.h"

// OpenCASCADE Core, Modeling, XCAF STEP Color, Shaders & Visualization Headers
#include <AIS_ColoredDrawer.hxx>
#include <AIS_ColoredShape.hxx>
#include <AIS_InteractiveContext.hxx>
#include <AIS_Point.hxx>
#include <AIS_Shape.hxx>
#include <AIS_TextLabel.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <Aspect_GradientFillMethod.hxx>
#include <Aspect_PolygonOffsetMode.hxx>
#include <Aspect_TypeOfDisplayText.hxx>
#include <Aspect_TypeOfMarker.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepGProp.hxx>
#include <BRepLProp_CLProps.hxx>
#include <BRepLProp_SLProps.hxx>
#include <BRepLib_FindSurface.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepTools.hxx>
#include <BRepTopAdaptor_FClass2d.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <Font_FontAspect.hxx>
#include <GProp_GProps.hxx>
#include <GeomAbs_CurveType.hxx>
#include <GeomAbs_Shape.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <GeomConvert_SurfToAnaSurf.hxx>
#include <Geom_CartesianPoint.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <gp_Pnt2d.hxx>
#include <Graphic3d_AspectFillArea3d.hxx>
#include <Graphic3d_BufferType.hxx>
#include <Graphic3d_Camera.hxx>
#include <Graphic3d_MaterialAspect.hxx>
#include <Graphic3d_RenderingParams.hxx>
#include <Graphic3d_ShaderObject.hxx>
#include <Graphic3d_ShaderProgram.hxx>
#include <Graphic3d_TypeOfBackfacingModel.hxx>
#include <Graphic3d_TypeOfShaderObject.hxx>
#include <Graphic3d_TypeOfShadingModel.hxx>
#include <Image_Format.hxx>
#include <Image_PixMap.hxx>
#include <Message_ProgressIndicator.hxx>
#include <Message_ProgressRange.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <OpenGl_Caps.hxx>
#include <Prs3d_Drawer.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Prs3d_PointAspect.hxx>
#include <Prs3d_ShadingAspect.hxx>
#include <Quantity_Color.hxx>
#include <Quantity_ColorRGBA.hxx>
#include <Interface_InterfaceModel.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <STEPConstruct.hxx>
#include <STEPConstruct_RenderingProperties.hxx>
#include <STEPConstruct_Styles.hxx>
#include <STEPControl_Reader.hxx>
#include <SelectMgr_EntityOwner.hxx>
#include <SelectMgr_SelectableObject.hxx>
#include <SelectMgr_ViewerSelector.hxx>
#include <StdSelect_BRepOwner.hxx>
#include <StdSelect_ViewerSelector3d.hxx>
#include <Standard_Failure.hxx>
#include <StepBasic_Product.hxx>
#include <StepBasic_ProductDefinition.hxx>
#include <StepBasic_ProductDefinitionFormation.hxx>
#include <StepGeom_GeometricRepresentationItem.hxx>
#include <StepRepr_RepresentationItem.hxx>
#include <StepShape_ShapeRepresentation.hxx>
#include <StepShape_TopologicalRepresentationItem.hxx>
#include <StepVisual_Colour.hxx>
#include <StepVisual_StyledItem.hxx>
#include <StepVisual_StyledItemTarget.hxx>
#include <NCollection_Sequence.hxx>
#include <TCollection_AsciiString.hxx>
#include <TCollection_ExtendedString.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TDF_Label.hxx>
#include <TDataStd_Name.hxx>
#include <TDocStd_Document.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS_Vertex.hxx>
#include <TransferBRep.hxx>
#include <Transfer_TransientProcess.hxx>
#include <V3d_AmbientLight.hxx>
#include <V3d_DirectionalLight.hxx>
#include <V3d_ImageDumpOptions.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>
#include <WNT_Window.hxx>
#include <XCAFApp_Application.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <XCAFDoc_ColorType.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XSControl_TransferReader.hxx>
#include <XSControl_WorkSession.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Cone.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Dir.hxx>
#include <gp_Lin.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Sphere.hxx>
#include <gp_Torus.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <IGESCAFControl_Reader.hxx>
#include <IGESControl_Reader.hxx>
#include <RWStl.hxx>

#include "file_assoc.h"
#include "mesh_3mf.h"
#include "vector_export.h"

#define WM_STEP_LOADED         (WM_USER + 100)
#define WM_STEP_FAILED         (WM_USER + 101)
#define WM_VECTOR_EXPORT_DONE  (WM_USER + 102)

#define IDC_PARTS_SEARCH_EDIT  3001

#define TIMER_RECOMPOSITE      2001
#define TIMER_LOAD_TICK        2002
#define TIMER_COPY_FEEDBACK    2004

#ifndef WM_DPICHANGED
#define WM_DPICHANGED        0x02E0
#endif

// Pure crisp white 3D canvas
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
static const Gdiplus::Color kColSuccess(255, 34, 139, 76);       // #228B4C 複製成功綠

enum class UiItemId {
    None = 0,
    BtnOpen,
    ModeLineArt,
    ModePureViewer,
    SliderOuter,
    EditOuterPx,
    StyleHybrid,
    StyleDepth,
    StyleLight,
    StyleUniform,
    SliderInner,
    EditInnerPx,
    ToggleStepColor,
    ToggleShading,
    ToggleTransparent,
    TogglePureLineArt,
    BtnExport,
    BtnExportVector,
    BtnFileAssoc
};

enum class CopyMode {
    Current = 0,
    TransparentPng,
    PureLineArt
};

enum class TopBarItemId {
    None = 0,
    BtnUndo,
    BtnRedo,
    BtnFit,
    BtnIso,
    BtnFront,
    BtnBack,
    BtnRight,
    BtnLeft,
    BtnTop,
    BtnPerspective,
    BtnMeasure,
    BtnPartsToggle,
    BtnCopyImage
};

enum class CreoView {
    Iso = 0,
    Front,
    Back,
    Right,
    Left,
    Top
};

enum class PartsActionId {
    None = 0,
    ShowAll,
    HideAll,
    CloseDrawer,
    ClearSearch,
    SelToggleVis,
    SelToggleTrans,
    SelIsolate,
    SelClear
};

enum class OuterLineStyle {
    Hybrid = 0, // Depth perspective + Studio light/shadow taper (ID signature look)
    Depth,      // Pure 3D depth perspective: closer foreground thicker, far background thinner
    Light,      // Studio light/shadow weight: top-left thin, bottom-right bold
    Uniform     // Classic uniform engineering outline
};

enum class ViewportBgPreset : int {
    White = 0,       // SolidWorks Plain White / 簡報去背與黑白線稿首選
    StudioLight = 1, // Rhino / KeyShot 棚拍淺灰 — 白色模型最清晰
    CreoBlue = 2,    // PTC Creo / Fusion 經典工程藍灰漸層
    WarmPaper = 3,   // 工業設計暖灰畫紙 — 柔和護眼襯托白/銀機身
    DarkSlate = 4    // Blender / Fusion 深灰工作區 — 高對比低疲勞
};

static constexpr int kViewportBgCount = 5;

struct ViewportBgSpec {
    const wchar_t* label;
    uint8_t topR, topG, topB;
    uint8_t botR, botG, botB;
    bool isGradient;
};

static const ViewportBgSpec kViewportBgSpecs[kViewportBgCount] = {
    {L"純白",     255, 255, 255, 255, 255, 255, false},
    {L"淺灰棚拍", 206, 212, 220, 236, 240, 245, true},
    {L"Creo 藍",  78,  114, 154, 178, 202, 226, true},
    {L"暖灰紙",   218, 208, 195, 238, 232, 222, true},
    {L"深灰護眼", 58,  65,  76,  86,  95,  108, true}
};

static const ViewportBgSpec& GetViewportBgSpec(ViewportBgPreset p) {
    int idx = std::clamp(static_cast<int>(p), 0, kViewportBgCount - 1);
    return kViewportBgSpecs[idx];
}

enum class NavMode {
    None = 0,
    Rotate,
    Pan,
    Zoom
};

enum class MeasureTool {
    Distance = 0, // Point / Edge / Face to Point / Edge / Face minimum distance (mm) + ΔX/ΔY/ΔZ
    Radius,       // Circular / Cylindrical / Spherical / Fillet Edge or Face radius R & diameter Ø (mm)
    Length,       // Any Edge arc/curve length (mm)
    Angle         // Angle between 2 Faces or straight Edges (deg)
};

enum class QuickBarBtnId {
    None = 0,
    Hide,
    Isolate,
    ToggleTrans,
    Measure
};

enum class MeasureBarBtnId {
    None = 0,
    ToolDistance,
    ToolRadius,
    ToolLength,
    ToolAngle,
    ToggleBBox,
    ClearMeasure,
    ExitMeasure
};

enum class ThemedMenuIcon {
    None = 0,
    Locate,
    Hide,
    Isolate,
    Transparent,
    Measure,
    ShowAll,
    ClearSel,
    CopyImg,
    CopyPng,
    CopyLine,
    ExportVec
};

struct ThemedMenuItem {
    UINT id = 0;               // 0 = separator
    std::wstring label;
    ThemedMenuIcon icon = ThemedMenuIcon::None;
    bool accent = false;       // subtle warm highlight accent
};

struct UiRect {
    float x = 0, y = 0, w = 0, h = 0;
    bool Contains(float px, float py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct QuickBarLayout {
    UiRect btnHide;
    UiRect btnIsolate;
    UiRect btnTrans;
    UiRect btnMeasure;
};

struct MeasureBarLayout {
    UiRect badgeTitle;
    UiRect btnDistance;
    UiRect btnRadius;
    UiRect btnLength;
    UiRect btnAngle;
    UiRect btnBBox;
    UiRect btnClear;
    UiRect btnExit;
};

struct PanelLayout {
    UiRect statusPill;
    UiRect btnOpen;
    UiRect btnModeLineArt;
    UiRect btnModePureViewer;

    UiRect cardWeights;
    UiRect outerValueBadge;
    UiRect sliderOuterHit;
    UiRect sliderOuterTrack;
    UiRect btnStyleHybrid;
    UiRect btnStyleDepth;
    UiRect btnStyleLight;
    UiRect btnStyleUniform;
    UiRect innerValueBadge;
    UiRect sliderInnerHit;
    UiRect sliderInnerTrack;

    UiRect cardDisplay;
    UiRect toggleStepColor;
    UiRect toggleShading;

    UiRect cardExport;
    UiRect toggleTransparent;
    UiRect togglePureLineArt;
    UiRect btnExport;
    UiRect btnExportVector;

    UiRect cardInfo;
    UiRect btnFileAssoc;
};

struct TopBarLayout {
    UiRect btnUndo;
    UiRect btnRedo;
    UiRect btnFit;
    UiRect btnIso;
    UiRect btnFront;
    UiRect btnBack;
    UiRect btnRight;
    UiRect btnLeft;
    UiRect btnTop;
    UiRect btnPerspective;
    UiRect btnMeasure;
    UiRect btnPartsToggle;
    UiRect btnCopyImage;
};

struct PartsPanelLayout {
    UiRect btnShowAll;
    UiRect btnHideAll;
    UiRect btnClose;
    UiRect searchBox;
    UiRect btnSearchClear;
    UiRect selCard;
    UiRect btnSelToggleVis;
    UiRect btnSelToggleTrans;
    UiRect btnSelIsolate;
    UiRect btnSelClear;
    UiRect listRect;
    float rowHeight = 30.0f;
};

using ShapeColorPair = std::pair<TopoDS_Shape, Quantity_Color>;

struct PartEntry {
    std::wstring name;
    TopoDS_Shape shape;
    bool visible = true;
    int treeNodeIdx = -1;

    // Instant O(1) per-part GPU presentation & pre-bound STEP colors (zero rebuild on hide/show!)
    Handle(AIS_ColoredShape) aisShape;
    bool displayed = false;
    bool appearanceDirty = true;
    bool hadCustomAspects = false;
    bool hadFaceBoundaryDraw = true;
    float appliedLineW = 1.0f;
    bool hasBaseColor = false;
    Quantity_Color baseColor = Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB);
    std::vector<ShapeColorPair> localColors;
    bool userTransparent = false;       // Independent user-toggled per-part translucency
};

struct TreeNode {
    std::wstring name;
    bool isAssembly = false;            // true = Creo 組件 (Assembly), false = 零件 (Part)
    int parentIdx = -1;                 // parent index in treeNodes (-1 = root)
    int depth = 0;                      // tree indentation level
    int partIdx = -1;                   // leaf part index in g_app.parts (-1 for assemblies)
    bool expanded = true;               // expand/collapse state for assemblies
    std::vector<int> children;          // child indices in treeNodes
};

// Edits-only Undo/Redo snapshot: tracks real parameter, visibility & transparency edits!
struct AppSnapshot {
    std::vector<uint8_t> partVis;
    std::vector<uint8_t> partTrans;
    bool lineArtMode = true;
    float outerWidth = 4.2f;
    float innerWidth = 1.0f;
    OuterLineStyle outerStyle = OuterLineStyle::Hybrid;
    bool showStepColors = true;
    bool enableShading = true;
    ViewportBgPreset bgPreset = ViewportBgPreset::White;
    std::wstring label;
};

struct LoadedStepResult {
    TopoDS_Shape shape;
    std::vector<ShapeColorPair> colors;
    std::vector<PartEntry> parts;
    std::vector<TreeNode> treeNodes;
    std::wstring fileName;
    double elapsedSec = 0.0;
    double sizeX = 0.0;
    double sizeY = 0.0;
    double sizeZ = 0.0;
    gp_Pnt center = gp_Pnt(0, 0, 0);
    bool isMeshOnly = false;
};

struct VectorExportDoneResult {
    bool ok = false;
    idlv::VectorExportFormat fmt = idlv::VectorExportFormat::SVG;
    std::wstring filePath;
    std::wstring errorMsg;
    size_t segCount = 0;
    double elapsedSec = 0.0;
};

struct AppState {
    HWND hwndMain = nullptr;
    HWND hwndPanel = nullptr;
    HWND hwndTopBar = nullptr;
    HWND hwndMeasureBar = nullptr;
    HWND hwndPartsPanel = nullptr;
    HWND hwndViewGL = nullptr;
    HWND hwndViewComp = nullptr;
    HWND hwndBgBar = nullptr;
    HWND hwndQuickBar = nullptr;
    HWND hwndMeasureCard = nullptr;

    ULONG_PTR gdiplusToken = 0;
    Gdiplus::Bitmap* catSprite = nullptr;
    IStream* catSpriteStream = nullptr;
    float baseDpiScale = 1.0f;
    float dpiScale = 1.0f;
    int panelWidth = 328;
    int topBarHeight = 46;
    int measureBarHeight = 42;
    int partsPanelWidth = 292;

    // Floating top-left viewport background color switcher state
    int bgBarHoverIdx = -1;
    bool bgBarTracking = false;

    // Floating near-part quick-action mini-toolbar state (Hide / Isolate / Measure)
    bool quickBarVisible = false;
    int quickBarAnchorX = 0;
    int quickBarAnchorY = 0;
    QuickBarLayout quickLayout;
    QuickBarBtnId quickHover = QuickBarBtnId::None;
    bool quickTracking = false;

    // Creo-style 3D Measure Mode state
    bool measureMode = false;
    bool measureWholeAsm = false;
    MeasureTool measureTool = MeasureTool::Distance;
    bool measureShowBBox = false;
    std::vector<int> measureTargetParts;
    std::vector<int> measureLazySubParts;
    std::wstring measurePartTitle;
    std::vector<uint8_t> measureSavedVis;
    bool measureSavedLineArtMode = true;
    bool measureSavedHasCamera = false;
    gp_Pnt measureSavedEye = gp_Pnt(0.0, 0.0, 100.0);
    gp_Pnt measureSavedCenter = gp_Pnt(0.0, 0.0, 0.0);
    gp_Dir measureSavedUp = gp_Dir(0.0, 1.0, 0.0);
    double measureSavedScale = 100.0;
    MeasureBarLayout measureLayout;
    MeasureBarBtnId measureHover = MeasureBarBtnId::None;
    bool measureTracking = false;

    // Active measurement picked entities, bounding box metrics, and 3D AIS annotations
    TopoDS_Shape measurePick1;
    TopoDS_Shape measurePick2;
    TopoDS_Shape measureHoverShape;
    ULONGLONG measureLastHoverTick = 0;
    bool measureHasBBox = false;
    double measureBBoxDX = 0.0;
    double measureBBoxDY = 0.0;
    double measureBBoxDZ = 0.0;
    std::wstring measureResultPrimary;
    std::wstring measureResultDetail;
    std::wstring measureCopyText;
    bool measureCardHoverCopy = false;
    bool measureCardTracking = false;
    bool measureCardCopiedFlash = false;
    std::vector<Handle(AIS_InteractiveObject)> measurePickAis;
    Handle(AIS_InteractiveObject) measureHoverAis;
    std::vector<Handle(AIS_InteractiveObject)> measureAnnotAis;
    std::vector<Handle(AIS_InteractiveObject)> measureBBoxAis;

    // Left sidebar UI state + inline numeric px editor
    PanelLayout layout;
    UiItemId hoverItem = UiItemId::None;
    UiItemId pressedItem = UiItemId::None;
    UiItemId draggingSlider = UiItemId::None;
    bool trackingMouse = false;
    float panelScrollY = 0.0f;
    float panelMaxScroll = 0.0f;
    HWND hwndInlineEdit = nullptr;
    HFONT hInlineEditFont = nullptr;
    HBRUSH hInlineEditBg = nullptr;
    UiItemId editingSlider = UiItemId::None;
    WNDPROC origInlineEditProc = nullptr;
    bool committingInlineEdit = false;

    // Top view & copy toolbar state
    TopBarLayout topLayout;
    TopBarItemId topHover = TopBarItemId::None;
    TopBarItemId topPressed = TopBarItemId::None;
    bool trackingTopBar = false;
    bool copyFeedbackActive = false;
    std::wstring copyFeedbackLabel = L"已複製圖片!";

    // Right collapsible Creo Model Tree (Assembly + Part hierarchy) state
    bool showPartsPanel = false;
    PartsPanelLayout partsLayout;
    HWND hwndPartsSearch = nullptr;
    HFONT hPartsSearchFont = nullptr;
    HBRUSH hPartsSearchBg = nullptr;
    std::wstring partsSearchQuery;
    std::vector<PartEntry> parts;
    std::vector<TreeNode> treeNodes;
    std::vector<int> visibleTreeRows;   // ordered treeNode indices currently visible (respecting expanded & search)
    std::vector<int> selectedParts;
    int primarySelectedPart = -1;
    float partsScrollY = 0.0f;
    float partsMaxScroll = 0.0f;
    int partsHoverRow = -1;             // index into visibleTreeRows
    bool partsHoverIsolate = false;
    bool partsHoverCheckbox = false;
    bool partsHoverChevron = false;
    PartsActionId partsActionHover = PartsActionId::None;
    PartsActionId partsActionPressed = PartsActionId::None;
    bool trackingPartsPanel = false;

    // File format, file association, and async vector export state
    bool isMeshOnlyModel = false;
    bool fileAssocEnabled = false;
    std::atomic<bool> isExportingVector{false};

    // Edits-only Undo / Redo timeline (Ctrl+Z / Ctrl+Y / Ctrl+Shift+Z)
    std::vector<AppSnapshot> history;
    int historyIdx = -1;
    bool restoringHistory = false;

    // Status feedback badge, progress bar & info text
    bool statusBusy = false;
    std::wstring statusBadgeText = L"已就緒";
    std::wstring modelInfoText;
    std::chrono::steady_clock::time_point loadStartTime;
    std::atomic<double> loadProgress{0.0};
    uint32_t loadAnimTick = 0;
    std::mutex progressMutex;
    std::wstring loadingStageText;

    // OpenCASCADE objects (per-part AIS_ColoredShape stored in g_app.parts for O(1) instant hide/show!)
    Handle(Aspect_DisplayConnection) displayConn;
    Handle(OpenGl_GraphicDriver) graphicDriver;
    Handle(V3d_Viewer) viewer;
    Handle(V3d_View) view;
    Handle(AIS_InteractiveContext) context;
    std::unordered_map<const SelectMgr_SelectableObject*, int> aisToPartIdx;
    Handle(AIS_Shape) highlightShape;
    Handle(Graphic3d_ShaderProgram) depthNormalShader;
    TopoDS_Shape fullShape;
    std::vector<ShapeColorPair> stepColors;
    gp_Pnt modelCenter = gp_Pnt(0.0, 0.0, 0.0);

    // Line-art & appearance settings
    bool lineArtMode = true;                        // true = Line-Art silhouette mode, false = Pure 60fps STEP Viewer
    float outerWidth = 4.2f;                        // 0.0 ~ 12.0 px
    float innerWidth = 1.0f;                        // 0.0 ~ 5.0 px
    OuterLineStyle outerStyle = OuterLineStyle::Hybrid;
    bool showStepColors = true;                     // Preserve original STEP colors by default
    bool enableShading = true;                      // Soft studio shading / clay look by default
    ViewportBgPreset bgPreset = ViewportBgPreset::White;
    bool usePerspective = false;
    bool transparentExport = false;                 // Transparent canvas background (model body opaque)
    bool pureLineArtExport = false;                 // Pure transparent line-art (no background AND no model fill)

    // Creo-style camera navigation & click-vs-drag detection state
    NavMode navMode = NavMode::None;
    bool pendingLClick = false;
    bool pendingRClick = false;
    bool pendingMClick = false;
    int downX = 0;
    int downY = 0;
    gp_Pnt rotPivot = gp_Pnt(0.0, 0.0, 0.0);
    int lastX = 0;
    int lastY = 0;

    std::atomic<bool> isLoading{false};
    std::atomic<bool> isClosing{false};

    // Cached 2x supersampled offscreen buffers for crisp 16x effective anti-aliasing
    int compWidth = 0;                     // Final display width (1x viewport)
    int compHeight = 0;                    // Final display height (1x viewport)
    int cachedRenderW = 0;                 // Supersampled render width (ss * compWidth)
    int cachedRenderH = 0;                 // Supersampled render height (ss * compHeight)
    int cachedSS = 1;                      // 2 when supersampled, 1 on ultra-wide 4K
    float cachedCapturedInnerW = 1.0f;     // Inner line width natively rendered by GPU
    bool hasComposite = false;
    bool cachedUsedColorOrShade = false;
    bool cachedBeautyHasActualBg = false;
    std::vector<uint8_t> cachedBeautyRGB;  // RW * RH * 3 (full beauty color/shaded + B-Rep edges)
    std::vector<float> cachedInnerInk;     // RW * RH [0..1] (pure white mode exact B-Rep ink)
    std::vector<float> cachedInnerDist;    // RW * RH EDT of inner lines
    std::vector<uint8_t> cachedObjMask;    // RW * RH (0 = background, 1 = model)
    std::vector<float> cachedDepth01;      // RW * RH 16-bit eye-space depth [0..1]
    std::vector<float> cachedNormalZ;      // RW * RH view-space |N.z| [0..1]
    bool cachedHasValidDepth = false;

    // Cached Voronoi EDT of outer silhouette & internal overlap silhouettes (at RW * RH)
    std::vector<float> cachedOuterDist;    // RW * RH distance to outer contour
    std::vector<int> cachedOuterNearest;   // RW * RH nearest outer contour seed index
    std::vector<int> cachedOuterSeeds;     // list of outer contour pixel indices
    std::vector<float> cachedOuterWeight;  // RW * RH smoothed local thickness multiplier for current style
    OuterLineStyle cachedOuterWeightStyle = OuterLineStyle::Uniform;
    bool cachedOuterWeightValid = false;

    std::vector<float> cachedIntSilDist;   // unused empty buffer kept for CompositeLineArtBGRA signature

    std::vector<uint8_t> compBGRA;         // W * H * 4 top-down BGRA for instant GDI display
};

static AppState g_app;

static bool IsPartSelected(int idx) {
    if (idx < 0) return false;
    return std::find(g_app.selectedParts.begin(), g_app.selectedParts.end(), idx) != g_app.selectedParts.end();
}

static bool HasVisibleTranslucentPart() {
    for (int i = 0; i < static_cast<int>(g_app.parts.size()); ++i) {
        const auto& p = g_app.parts[static_cast<size_t>(i)];
        if (!p.visible) continue;
        if (p.userTransparent) return true;
        if (g_app.measureMode && !g_app.measureWholeAsm &&
            std::find(g_app.measureTargetParts.begin(), g_app.measureTargetParts.end(), i) == g_app.measureTargetParts.end()) {
            return true;
        }
    }
    return false;
}

static void ClearSelectedParts() {
    g_app.selectedParts.clear();
    g_app.primarySelectedPart = -1;
}

static void SetSingleSelectedPart(int idx) {
    g_app.selectedParts.clear();
    if (idx >= 0 && idx < static_cast<int>(g_app.parts.size())) {
        g_app.selectedParts.push_back(idx);
        g_app.primarySelectedPart = idx;
    } else {
        g_app.primarySelectedPart = -1;
    }
}

static void TogglePartSelection(int idx) {
    if (idx < 0 || idx >= static_cast<int>(g_app.parts.size())) return;
    auto it = std::find(g_app.selectedParts.begin(), g_app.selectedParts.end(), idx);
    if (it != g_app.selectedParts.end()) {
        g_app.selectedParts.erase(it);
        g_app.primarySelectedPart = g_app.selectedParts.empty() ? -1 : g_app.selectedParts.back();
    } else {
        g_app.selectedParts.push_back(idx);
        g_app.primarySelectedPart = idx;
    }
}

static int CountVisibleSelectedParts() {
    int vis = 0;
    const int n = static_cast<int>(g_app.parts.size());
    for (int idx : g_app.selectedParts) {
        if (idx >= 0 && idx < n && g_app.parts[static_cast<size_t>(idx)].visible) {
            ++vis;
        }
    }
    return vis;
}

// -----------------------------------------------------------------------------
// Crash Resilience: Windows SEH + OCCT Standard_Failure + C++ Exception Guards
// -----------------------------------------------------------------------------

static void WriteDiagLog(const std::string& msg) {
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

static bool CallWithSEH(void (*fn)(void*), void* ctx, DWORD* outCode) {
    __try {
        fn(ctx);
        if (outCode) *outCode = 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (outCode) *outCode = GetExceptionCode();
        return false;
    }
}

template <typename Fn>
static bool SafeInvoke(Fn&& fn, std::wstring* outError = nullptr) {
    struct Ctx {
        Fn* func;
        std::string cppErr;
        bool hasCppErr = false;
    } ctx{&fn};

    auto thunk = [](void* p) {
        auto* c = static_cast<Ctx*>(p);
        try {
            (*c->func)();
        } catch (const Standard_Failure& ex) {
            c->hasCppErr = true;
            c->cppErr = ex.GetMessageString() ? ex.GetMessageString() : "OCCT Standard_Failure";
        } catch (const std::exception& ex) {
            c->hasCppErr = true;
            c->cppErr = ex.what() ? ex.what() : "std::exception";
        } catch (...) {
            c->hasCppErr = true;
            c->cppErr = "Unknown C++ exception";
        }
    };

    DWORD sehCode = 0;
    if (!CallWithSEH(thunk, &ctx, &sehCode)) {
        std::ostringstream oss;
        oss << "SEH Exception 0x" << std::hex << std::uppercase << sehCode;
        WriteDiagLog(oss.str());
        if (outError) {
            std::wostringstream woss;
            woss << L"系統保護攔截例外 (0x" << std::hex << std::uppercase << sehCode << L")";
            *outError = woss.str();
        }
        return false;
    }
    if (ctx.hasCppErr) {
        WriteDiagLog("C++/OCCT Exception: " + ctx.cppErr);
        if (outError) {
            *outError = std::wstring(ctx.cppErr.begin(), ctx.cppErr.end());
        }
        return false;
    }
    return true;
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

static void ApplyThemedTitleBar(HWND hwnd) {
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

static void ShowThemedNoticeDialog(
    HWND owner,
    const std::wstring& title,
    const std::wstring& headline,
    const std::wstring& body,
    bool isError = false);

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

static float Sf(float px) { return px * g_app.dpiScale; }
static int Si(float px) { return static_cast<int>(std::lround(px * g_app.dpiScale)); }

static std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], len, nullptr, nullptr);
    return out;
}

static std::wstring Utf8ToWide(const std::string& s) {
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

static void RepaintTopBarNow() {
    if (!g_app.hwndTopBar) return;
    InvalidateRect(g_app.hwndTopBar, nullptr, FALSE);
    UpdateWindow(g_app.hwndTopBar);
}

static void RepaintPartsPanelNow() {
    if (!g_app.hwndPartsPanel || !g_app.showPartsPanel) return;
    InvalidateRect(g_app.hwndPartsPanel, nullptr, FALSE);
    UpdateWindow(g_app.hwndPartsPanel);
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
// Custom OCCT GLSL Shader: Encodes 16-bit Depth (R,G) + View Normal |N.z| (B)
// -----------------------------------------------------------------------------

static Handle(Graphic3d_ShaderProgram) CreateDepthNormalShader() {
    static const char* kVS =
        "varying vec3 vNormal;\n"
        "void main() {\n"
        "  vec4 n = occWorldViewMatrixInverseTranspose * occModelWorldMatrixInverseTranspose * vec4(occNormal, 0.0);\n"
        "  vNormal = normalize(n.xyz);\n"
        "  gl_Position = occProjectionMatrix * occWorldViewMatrix * occModelWorldMatrix * occVertex;\n"
        "}\n";

    static const char* kFS =
        "varying vec3 vNormal;\n"
        "void main() {\n"
        "  float z = clamp(gl_FragCoord.z, 0.0, 1.0) * 0.98 + 0.01;\n"
        "  float zScaled = z * 255.0;\n"
        "  float hi = floor(zScaled) / 255.0;\n"
        "  float lo = fract(zScaled);\n"
        "  float facing = clamp(abs(normalize(vNormal).z), 0.0, 1.0) * 0.95 + 0.05;\n"
        "  occSetFragColor(vec4(hi, lo, facing, 1.0));\n"
        "}\n";

    Handle(Graphic3d_ShaderProgram) prog = new Graphic3d_ShaderProgram();
    prog->AttachShader(Graphic3d_ShaderObject::CreateFromSource(Graphic3d_TOS_VERTEX, kVS));
    prog->AttachShader(Graphic3d_ShaderObject::CreateFromSource(Graphic3d_TOS_FRAGMENT, kFS));
    return prog;
}

// -----------------------------------------------------------------------------
// Exact O(W*H) 2D Euclidean Distance + Voronoi Nearest-Seed Transform
// -----------------------------------------------------------------------------

static void EDT1DArg(
    const float* f, float* d, int* argmin, int n,
    std::vector<int>& v, std::vector<double>& z)
{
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
        if (argmin) argmin[q] = r;
    }
}

static void RunEDT2DWithNearest(
    int w, int h,
    std::vector<float>& grid,
    std::vector<int>* outNearest)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    const int maxDim = std::max(w, h);
    std::vector<int> v(static_cast<size_t>(maxDim));
    std::vector<double> z(static_cast<size_t>(maxDim) + 1);
    std::vector<float> colIn(static_cast<size_t>(h));
    std::vector<float> colOut(static_cast<size_t>(h));
    std::vector<int> colArg(static_cast<size_t>(h));
    std::vector<int> colNearestY;
    if (outNearest) {
        colNearestY.assign(total, 0);
        outNearest->assign(total, -1);
    }

    // Pass 1: along columns
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            colIn[y] = grid[static_cast<size_t>(y) * w + x];
        }
        EDT1DArg(colIn.data(), colOut.data(), outNearest ? colArg.data() : nullptr, h, v, z);
        for (int y = 0; y < h; ++y) {
            size_t idx = static_cast<size_t>(y) * w + x;
            grid[idx] = colOut[y];
            if (outNearest) colNearestY[idx] = colArg[y];
        }
    }

    // Pass 2: along rows
    std::vector<float> rowOut(static_cast<size_t>(w));
    std::vector<int> rowArg(static_cast<size_t>(w));
    for (int y = 0; y < h; ++y) {
        size_t rowBase = static_cast<size_t>(y) * w;
        float* rowPtr = grid.data() + rowBase;
        EDT1DArg(rowPtr, rowOut.data(), outNearest ? rowArg.data() : nullptr, w, v, z);
        for (int x = 0; x < w; ++x) {
            rowPtr[x] = std::sqrt(std::max(0.0f, rowOut[x]));
            if (outNearest) {
                int sx = rowArg[x];
                int sy = colNearestY[rowBase + sx];
                (*outNearest)[rowBase + x] = sy * w + sx;
            }
        }
    }
}

// Compute 2D Outermost Silhouette Distance + Nearest Seed + Seed List
static void ComputeOuterSilhouetteData(
    int w, int h,
    const std::vector<uint8_t>& objMask,
    std::vector<float>& outDist,
    std::vector<int>& outNearest,
    std::vector<int>& outSeeds)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    constexpr float kInf = 1e9f;
    outDist.assign(total, kInf);
    outNearest.assign(total, -1);
    outSeeds.clear();
    if (objMask.size() != total) return;

    // Flood-fill exterior background from all 4 borders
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

    // Also include genuine enclosed through-holes (background regions with area >= 24 px,
    // immune to 1px mesh cracks) so hollow curved shells, handles, and bezels keep crisp silhouettes!
    std::vector<uint8_t> visitedHole(total, 0);
    std::vector<int> holeComp;
    holeComp.reserve(256);
    for (int y = 1; y < h - 1; ++y) {
        const size_t row = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 1; x < w - 1; ++x) {
            const size_t startIdx = row + static_cast<size_t>(x);
            if (objMask[startIdx] != 0 || exteriorBg[startIdx] != 0 || visitedHole[startIdx] != 0) continue;

            holeComp.clear();
            visitedHole[startIdx] = 1;
            holeComp.push_back(static_cast<int>(startIdx));
            for (size_t qh = 0; qh < holeComp.size(); ++qh) {
                int c = holeComp[qh];
                int cx = c % w;
                int cy = c / w;
                auto tryPush = [&](int nx, int ny) {
                    size_t ni = static_cast<size_t>(ny) * static_cast<size_t>(w) + static_cast<size_t>(nx);
                    if (objMask[ni] == 0 && exteriorBg[ni] == 0 && visitedHole[ni] == 0) {
                        visitedHole[ni] = 1;
                        holeComp.push_back(static_cast<int>(ni));
                    }
                };
                if (cx > 0) tryPush(cx - 1, cy);
                if (cx + 1 < w) tryPush(cx + 1, cy);
                if (cy > 0) tryPush(cx, cy - 1);
                if (cy + 1 < h) tryPush(cx, cy + 1);
            }
            if (holeComp.size() >= 24) {
                for (int p : holeComp) {
                    exteriorBg[static_cast<size_t>(p)] = 1;
                }
            }
        }
    }

    for (int y = 0; y < h; ++y) {
        const size_t row = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 0; x < w; ++x) {
            const size_t idx = row + static_cast<size_t>(x);
            if (objMask[idx] == 0) continue;

            bool touchesBg = false;
            if (x > 0 && exteriorBg[idx - 1]) touchesBg = true;
            else if (x + 1 < w && exteriorBg[idx + 1]) touchesBg = true;
            else if (y > 0 && exteriorBg[idx - w]) touchesBg = true;
            else if (y + 1 < h && exteriorBg[idx + w]) touchesBg = true;

            if (touchesBg) {
                outDist[idx] = 0.0f;
                outSeeds.push_back(static_cast<int>(idx));
            }
        }
    }

    if (!outSeeds.empty()) {
        RunEDT2DWithNearest(w, h, outDist, &outNearest);
    }
}

// Compute Perspective / Studio Light-Shadow Weight Multiplier along Outer Silhouette Seeds
static void ComputeOuterStyleWeights(
    int w, int h,
    const std::vector<uint8_t>& objMask,
    const std::vector<float>& depth01,
    bool hasValidDepth,
    const std::vector<int>& outerSeeds,
    OuterLineStyle style,
    std::vector<float>& outWeights)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    outWeights.assign(total, 1.0f);
    if (outerSeeds.empty() || style == OuterLineStyle::Uniform) return;

    // CRITICAL: outerSeeds come from 4x MSAA alpha edges, while depth01 is 0x MSAA!
    // Directly reading depth01[seed] hits background (1.0f) on alternating sub-pixel curve steps,
    // causing alternating thick/thin beads! Always sample the minimum valid interior depth in a 5x5
    // neighborhood so every silhouette seed gets clean foreground depth and zMax is never poisoned to 1.0f.
    std::vector<float> seedDepth(outerSeeds.size(), 1.0f);
    std::vector<uint8_t> hasSeedDepth(outerSeeds.size(), 0);
    float zMin = 1.0f, zMax = 0.0f;
    size_t validDepthSeeds = 0;

    if (hasValidDepth && depth01.size() == total) {
        for (size_t k = 0; k < outerSeeds.size(); ++k) {
            const int idx = outerSeeds[k];
            const int x = idx % w;
            const int y = idx / w;
            float bestZ = 1.0f;
            bool found = false;
            for (int dy = -2; dy <= 2; ++dy) {
                int ny = y + dy;
                if (ny < 0 || ny >= h) continue;
                const size_t nRow = static_cast<size_t>(ny) * static_cast<size_t>(w);
                for (int dx = -2; dx <= 2; ++dx) {
                    int nx = x + dx;
                    if (nx < 0 || nx >= w) continue;
                    float z = depth01[nRow + static_cast<size_t>(nx)];
                    if (z >= 0.0f && z < 0.99999f) {
                        if (!found || z < bestZ) {
                            bestZ = z;
                            found = true;
                        }
                    }
                }
            }
            if (found) {
                seedDepth[k] = bestZ;
                hasSeedDepth[k] = 1;
                if (bestZ < zMin) zMin = bestZ;
                if (bestZ > zMax) zMax = bestZ;
                ++validDepthSeeds;
            }
        }
    }
    const bool useSeedDepth = (validDepthSeeds > 16 && (zMax - zMin) > 1e-6f);
    const float zRange = std::max(zMax - zMin, 1e-6f);

    std::vector<uint8_t> isSeed(total, 0);
    for (size_t k = 0; k < outerSeeds.size(); ++k) {
        const int idx = outerSeeds[k];
        isSeed[static_cast<size_t>(idx)] = 1;
        const int x = idx % w;
        const int y = idx / w;

        // 1. 3D Depth Proximity factor (1.0 = closest foreground, 0.0 = farthest background)
        float depthNear = 0.5f;
        if (useSeedDepth && hasSeedDepth[k]) {
            depthNear = std::clamp(1.0f - (seedDepth[k] - zMin) / zRange, 0.0f, 1.0f);
        } else {
            // Fallback diagonal perspective if depth unavailable
            depthNear = std::clamp(0.5f * (static_cast<float>(x) / w) + 0.5f * (static_cast<float>(y) / h), 0.0f, 1.0f);
        }

        // 2. Smooth Gaussian-weighted 2D Outward Normal (+-4 px window eliminates stair-step normal jitter!)
        float gx = 0.0f, gy = 0.0f;
        for (int dy = -4; dy <= 4; ++dy) {
            int ny = std::clamp(y + dy, 0, h - 1);
            const size_t nRow = static_cast<size_t>(ny) * static_cast<size_t>(w);
            for (int dx = -4; dx <= 4; ++dx) {
                if (dx == 0 && dy == 0) continue;
                int nx = std::clamp(x + dx, 0, w - 1);
                if (objMask[nRow + static_cast<size_t>(nx)]) {
                    float d2 = static_cast<float>(dx * dx + dy * dy);
                    float gw = std::exp(-d2 * 0.125f);
                    gx -= gw * static_cast<float>(dx);
                    gy -= gw * static_cast<float>(dy);
                }
            }
        }
        float gl = std::sqrt(gx * gx + gy * gy);
        float shadowFactor = 0.5f;
        if (gl > 1e-4f) {
            gx /= gl;
            gy /= gl;
            // Light from top-left (-0.65, -0.76); opposite shadow side (+0.65, +0.76) gets heavier stroke!
            float dotShadow = gx * 0.65f + gy * 0.76f;
            shadowFactor = std::clamp((dotShadow + 1.0f) * 0.5f, 0.0f, 1.0f);
        }

        float wMult = 1.0f;
        if (style == OuterLineStyle::Depth) {
            // Red arrow foreground -> 1.50x thick; Blue arrow background -> 0.35x delicate
            wMult = 0.35f + 1.15f * std::pow(depthNear, 0.85f);
        } else if (style == OuterLineStyle::Light) {
            // Hand-sketch studio light weight: lit top-left 0.40x -> shadow bottom-right 1.48x
            wMult = 0.40f + 1.08f * shadowFactor;
        } else {
            // Hybrid ID signature: 65% depth perspective + 35% grounded light/shadow weight
            float comb = 0.65f * depthNear + 0.35f * shadowFactor;
            wMult = 0.38f + 1.14f * comb;
        }
        outWeights[static_cast<size_t>(idx)] = wMult;
    }

    // Smooth weights along the contour seeds (14 passes over +-3 px -> silky, bead-free calligraphy taper!)
    std::vector<float> tmp(outerSeeds.size());
    for (int iter = 0; iter < 14; ++iter) {
        for (size_t k = 0; k < outerSeeds.size(); ++k) {
            const int idx = outerSeeds[k];
            const int x = idx % w;
            const int y = idx / w;
            float sum = outWeights[static_cast<size_t>(idx)] * 2.0f;
            float cnt = 2.0f;
            for (int dy = -3; dy <= 3; ++dy) {
                int ny = y + dy;
                if (ny < 0 || ny >= h) continue;
                const size_t nRow = static_cast<size_t>(ny) * static_cast<size_t>(w);
                for (int dx = -3; dx <= 3; ++dx) {
                    int nx = x + dx;
                    if (nx < 0 || nx >= w) continue;
                    size_t ni = nRow + static_cast<size_t>(nx);
                    if (isSeed[ni]) {
                        sum += outWeights[ni];
                        cnt += 1.0f;
                    }
                }
            }
            tmp[k] = sum / cnt;
        }
        for (size_t k = 0; k < outerSeeds.size(); ++k) {
            outWeights[static_cast<size_t>(outerSeeds[k])] = tmp[k];
        }
    }
}

static inline float SmoothStep01(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static void CompositeLineArtBGRA(
    int w, int h,
    bool useBeautyColorOrShade,
    const std::vector<uint8_t>& beautyRGB,
    const std::vector<float>& innerInk,
    const std::vector<float>& innerDist,
    const std::vector<uint8_t>& objMask,
    const std::vector<float>& outerDist,
    const std::vector<int>& outerNearest,
    const std::vector<float>& outerWeight,
    bool drawInternalSil,
    const std::vector<float>& intSilDist,
    float outerWidthPx,
    float innerWidthPx,
    float capturedInnerWidthPx,
    bool transparentBg,
    std::vector<uint8_t>& outBGRA,
    bool pureLineArtTransparent = false,
    bool beautyHasActualBg = false,
    const std::vector<uint8_t>* translucentAlpha = nullptr)
{
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    outBGRA.resize(total * 4);

    const bool drawOuter = (outerWidthPx > 0.05f) && (outerDist.size() == total);
    const bool hasOuterNearest = (outerNearest.size() == total) && (outerWeight.size() == total);

    const float capInner = std::max(0.5f, capturedInnerWidthPx);
    const bool drawInner = (!useBeautyColorOrShade) && (innerWidthPx > 0.05f) && (innerInk.size() == total);
    // Only use EDT dilation during interactive drag preview when wider than native GPU capture
    const bool dilateInner = drawInner && (innerWidthPx > capInner + 0.15f) && (innerDist.size() == total);
    const float innerExtraHalf = (innerWidthPx - capInner) * 0.5f;

    const bool doIntSil = drawInternalSil && (intSilDist.size() == total);
    const float intSilHalf = std::max(std::max(0.75f, innerWidthPx * 0.60f), outerWidthPx * 0.22f);
    const float aaFeather = 1.35f;

    const ViewportBgSpec& bgSpec = GetViewportBgSpec(g_app.bgPreset);
    const bool hasCustomBg = (!transparentBg && !pureLineArtTransparent && g_app.bgPreset != ViewportBgPreset::White);
    const bool hasObjMask = (objMask.size() == total);
    const bool hasTransAlpha = (translucentAlpha != nullptr && translucentAlpha->size() == total);
    const float invHm1 = (h > 1) ? (1.0f / static_cast<float>(h - 1)) : 0.0f;

    for (size_t i = 0; i < total; ++i) {
        // 1. Variable-thickness perspective outer silhouette ink (smooth cubic anti-aliasing)
        float outInk = 0.0f;
        if (drawOuter) {
            float dOut = outerDist[i];
            if (dOut < outerWidthPx * 0.9f + 2.5f) {
                float mult = 1.0f;
                if (hasOuterNearest) {
                    int sIdx = outerNearest[i];
                    if (sIdx >= 0 && static_cast<size_t>(sIdx) < total) {
                        mult = outerWeight[static_cast<size_t>(sIdx)];
                    }
                }
                float localHalf = outerWidthPx * mult * 0.5f;
                if (dOut < localHalf + aaFeather) {
                    outInk = SmoothStep01((localHalf + aaFeather * 0.55f - dOut) / aaFeather);
                }
            }
        }

        // 2. Internal part-overlap silhouette ink (smooth cubic anti-aliasing)
        float silInk = 0.0f;
        if (doIntSil) {
            float dSil = intSilDist[i];
            if (dSil < intSilHalf + aaFeather) {
                silInk = SmoothStep01((intSilHalf + aaFeather * 0.50f - dSil) / aaFeather);
            }
        }

        // 3. Base surface + native GPU anti-aliased B-Rep inner lines
        float baseR = kCanvasR, baseG = kCanvasG, baseB = kCanvasB;
        float lineInk = std::max(outInk, silInk);
        const bool isInsideObj = hasObjMask ? (objMask[i] != 0) : true;

        if (hasCustomBg && !isInsideObj && !beautyHasActualBg) {
            const float ty = static_cast<float>(i / static_cast<size_t>(w)) * invHm1;
            baseR = static_cast<float>(bgSpec.topR) + static_cast<float>(bgSpec.botR - bgSpec.topR) * ty;
            baseG = static_cast<float>(bgSpec.topG) + static_cast<float>(bgSpec.botG - bgSpec.topG) * ty;
            baseB = static_cast<float>(bgSpec.topB) + static_cast<float>(bgSpec.botB - bgSpec.topB) * ty;
        } else if (useBeautyColorOrShade && beautyRGB.size() == total * 3) {
            baseR = static_cast<float>(beautyRGB[i * 3 + 0]);
            baseG = static_cast<float>(beautyRGB[i * 3 + 1]);
            baseB = static_cast<float>(beautyRGB[i * 3 + 2]);
        } else if (drawInner) {
            float inVal = 0.0f;
            if (!dilateInner) {
                float ratio = std::clamp(innerWidthPx / capInner, 0.0f, 1.0f);
                inVal = std::clamp(innerInk[i] * ratio, 0.0f, 1.0f);
            } else {
                float dIn = innerDist[i];
                float dilIn = (dIn < innerExtraHalf + aaFeather)
                                  ? SmoothStep01((innerExtraHalf + aaFeather * 0.5f - dIn) / aaFeather)
                                  : 0.0f;
                inVal = std::max(innerInk[i], dilIn);
            }
            lineInk = std::max(lineInk, inVal);
        }

        if (pureLineArtTransparent) {
            // Pure transparent line-art: BOTH canvas background AND model interior faces are 100% transparent,
            // preserving ONLY crisp anti-aliased charcoal-black lines (outer + internal overlap + B-Rep edges)!
            float lum = (0.299f * baseR + 0.587f * baseG + 0.114f * baseB) / 255.0f;
            float beautyInk = std::clamp(1.0f - lum, 0.0f, 1.0f);
            float totalInk = std::max(lineInk, beautyInk);
            uint8_t a = static_cast<uint8_t>(std::lround(255.0f * totalInk));
            outBGRA[i * 4 + 0] = 16;
            outBGRA[i * 4 + 1] = 14;
            outBGRA[i * 4 + 2] = 14;
            outBGRA[i * 4 + 3] = a;
            continue;
        }

        // Blend dark ink (charcoal-black 14,14,16 looks richer & less harsh than flat 0,0,0)
        const float inv = 1.0f - lineInk;
        uint8_t finalR = static_cast<uint8_t>(std::lround(baseR * inv + 14.0f * lineInk));
        uint8_t finalG = static_cast<uint8_t>(std::lround(baseG * inv + 14.0f * lineInk));
        uint8_t finalB = static_cast<uint8_t>(std::lround(baseB * inv + 16.0f * lineInk));

        if (!transparentBg) {
            outBGRA[i * 4 + 0] = finalB;
            outBGRA[i * 4 + 1] = finalG;
            outBGRA[i * 4 + 2] = finalR;
            outBGRA[i * 4 + 3] = 255;
        } else {
            bool inside = hasObjMask ? (objMask[i] != 0) : (lineInk > 0.0f);
            bool isOpaqueObj = hasTransAlpha ? ((*translucentAlpha)[i] == 255) : inside;
            if (isOpaqueObj) {
                outBGRA[i * 4 + 0] = finalB;
                outBGRA[i * 4 + 1] = finalG;
                outBGRA[i * 4 + 2] = finalR;
                outBGRA[i * 4 + 3] = 255;
            } else if (hasTransAlpha && (*translucentAlpha)[i] > 0) {
                // Porter-Duff "over": dark line ink over unpremultiplied translucent shell pixel
                const float aGlass = static_cast<float>((*translucentAlpha)[i]) / 255.0f;
                const float aOut = lineInk + aGlass * (1.0f - lineInk);
                if (aOut > 1e-4f) {
                    const float wGlass = aGlass * (1.0f - lineInk);
                    const float outR = (14.0f * lineInk + baseR * wGlass) / aOut;
                    const float outG = (14.0f * lineInk + baseG * wGlass) / aOut;
                    const float outB = (16.0f * lineInk + baseB * wGlass) / aOut;
                    outBGRA[i * 4 + 0] = static_cast<uint8_t>(std::clamp(std::lround(outB), 0l, 255l));
                    outBGRA[i * 4 + 1] = static_cast<uint8_t>(std::clamp(std::lround(outG), 0l, 255l));
                    outBGRA[i * 4 + 2] = static_cast<uint8_t>(std::clamp(std::lround(outR), 0l, 255l));
                    outBGRA[i * 4 + 3] = static_cast<uint8_t>(std::clamp(std::lround(aOut * 255.0f), 0l, 255l));
                } else {
                    outBGRA[i * 4 + 0] = 0;
                    outBGRA[i * 4 + 1] = 0;
                    outBGRA[i * 4 + 2] = 0;
                    outBGRA[i * 4 + 3] = 0;
                }
            } else {
                uint8_t a = static_cast<uint8_t>(std::lround(255.0f * lineInk));
                outBGRA[i * 4 + 0] = 16;
                outBGRA[i * 4 + 1] = 14;
                outBGRA[i * 4 + 2] = 14;
                outBGRA[i * 4 + 3] = a;
            }
        }
    }
}

// High-quality 2x2 area box filter for 2x2 SSAA downsampling (alpha-weighted for transparent PNGs)
static void DownsampleBGRA2x(
    int dstW, int dstH,
    const std::vector<uint8_t>& src2x,
    std::vector<uint8_t>& dst)
{
    const int srcW = dstW * 2;
    dst.resize(static_cast<size_t>(dstW) * static_cast<size_t>(dstH) * 4);
    for (int y = 0; y < dstH; ++y) {
        const uint8_t* r0 = src2x.data() + static_cast<size_t>(y * 2) * static_cast<size_t>(srcW) * 4;
        const uint8_t* r1 = src2x.data() + static_cast<size_t>(y * 2 + 1) * static_cast<size_t>(srcW) * 4;
        uint8_t* out = dst.data() + static_cast<size_t>(y) * static_cast<size_t>(dstW) * 4;
        for (int x = 0; x < dstW; ++x) {
            const int sx = x * 8;
            const int a00 = r0[sx + 3], a01 = r0[sx + 7], a10 = r1[sx + 3], a11 = r1[sx + 7];
            const int aSum = a00 + a01 + a10 + a11;
            const int aAvg = (aSum + 2) >> 2;
            if (aSum == 1020) {
                out[x * 4 + 0] = static_cast<uint8_t>((r0[sx + 0] + r0[sx + 4] + r1[sx + 0] + r1[sx + 4] + 2) >> 2);
                out[x * 4 + 1] = static_cast<uint8_t>((r0[sx + 1] + r0[sx + 5] + r1[sx + 1] + r1[sx + 5] + 2) >> 2);
                out[x * 4 + 2] = static_cast<uint8_t>((r0[sx + 2] + r0[sx + 6] + r1[sx + 2] + r1[sx + 6] + 2) >> 2);
                out[x * 4 + 3] = 255;
            } else if (aSum == 0) {
                out[x * 4 + 0] = 0;
                out[x * 4 + 1] = 0;
                out[x * 4 + 2] = 0;
                out[x * 4 + 3] = 0;
            } else {
                out[x * 4 + 0] = static_cast<uint8_t>((r0[sx + 0] * a00 + r0[sx + 4] * a01 + r1[sx + 0] * a10 + r1[sx + 4] * a11 + aSum / 2) / aSum);
                out[x * 4 + 1] = static_cast<uint8_t>((r0[sx + 1] * a00 + r0[sx + 5] * a01 + r1[sx + 1] * a10 + r1[sx + 5] * a11 + aSum / 2) / aSum);
                out[x * 4 + 2] = static_cast<uint8_t>((r0[sx + 2] * a00 + r0[sx + 6] * a01 + r1[sx + 2] * a10 + r1[sx + 6] * a11 + aSum / 2) / aSum);
                out[x * 4 + 3] = static_cast<uint8_t>(aAvg);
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

static bool EncodeBGRAtoPNGMemory(int width, int height, const uint8_t* bgraData, std::vector<uint8_t>& outPng) {
    if (!bgraData || width <= 0 || height <= 0) return false;
    outPng.clear();

    IWICImagingFactory* factory = nullptr;
    IStream* memStream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;

    HRESULT hr = CoCreateInstance(
        CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (SUCCEEDED(hr)) hr = CreateStreamOnHGlobal(nullptr, TRUE, &memStream);
    if (SUCCEEDED(hr)) hr = factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder);
    if (SUCCEEDED(hr)) hr = encoder->Initialize(memStream, WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr)) hr = encoder->CreateNewFrame(&frame, nullptr);
    if (SUCCEEDED(hr)) hr = frame->Initialize(nullptr);
    if (SUCCEEDED(hr)) hr = frame->SetSize(static_cast<UINT>(width), static_cast<UINT>(height));

    WICPixelFormatGUID pixFmt = GUID_WICPixelFormat32bppBGRA;
    if (SUCCEEDED(hr)) hr = frame->SetPixelFormat(&pixFmt);

    const UINT stride = static_cast<UINT>(width) * 4;
    const UINT bufSize = stride * static_cast<UINT>(height);
    if (SUCCEEDED(hr)) {
        hr = frame->WritePixels(static_cast<UINT>(height), stride, bufSize, const_cast<BYTE*>(bgraData));
    }
    if (SUCCEEDED(hr)) hr = frame->Commit();
    if (SUCCEEDED(hr)) hr = encoder->Commit();

    if (SUCCEEDED(hr)) {
        STATSTG st = {};
        if (SUCCEEDED(memStream->Stat(&st, STATFLAG_NONAME)) && st.cbSize.QuadPart > 0) {
            HGLOBAL hMem = nullptr;
            if (SUCCEEDED(GetHGlobalFromStream(memStream, &hMem)) && hMem) {
                const size_t sz = static_cast<size_t>(st.cbSize.QuadPart);
                void* src = GlobalLock(hMem);
                if (src) {
                    outPng.resize(sz);
                    memcpy(outPng.data(), src, sz);
                    GlobalUnlock(hMem);
                }
            }
        }
    }

    if (frame) frame->Release();
    if (encoder) encoder->Release();
    if (memStream) memStream->Release();
    if (factory) factory->Release();
    return !outPng.empty();
}

// Copies BOTH native "PNG" (full alpha transparency in PowerPoint!) and CF_DIB (universal paste)
static bool CopyBGRAtoClipboardForPPT(HWND owner, int width, int height, const uint8_t* bgraData) {
    if (!bgraData || width <= 0 || height <= 0) return false;

    std::vector<uint8_t> pngBytes;
    bool hasPng = EncodeBGRAtoPNGMemory(width, height, bgraData, pngBytes);

    // Prepare bottom-up 24-bit white-composited CF_DIB for universal app compatibility
    const int rowStride24 = ((width * 3) + 3) & ~3;
    const size_t dibPixelsSize = static_cast<size_t>(rowStride24) * static_cast<size_t>(height);
    const size_t dibTotalSize = sizeof(BITMAPINFOHEADER) + dibPixelsSize;

    HGLOBAL hDib = GlobalAlloc(GMEM_MOVEABLE, dibTotalSize);
    if (!hDib) return false;
    uint8_t* dibPtr = static_cast<uint8_t*>(GlobalLock(hDib));
    if (!dibPtr) {
        GlobalFree(hDib);
        return false;
    }
    BITMAPINFOHEADER* bih = reinterpret_cast<BITMAPINFOHEADER*>(dibPtr);
    memset(bih, 0, sizeof(BITMAPINFOHEADER));
    bih->biSize = sizeof(BITMAPINFOHEADER);
    bih->biWidth = width;
    bih->biHeight = height; // positive = bottom-up DIB
    bih->biPlanes = 1;
    bih->biBitCount = 24;
    bih->biCompression = BI_RGB;
    bih->biSizeImage = static_cast<DWORD>(dibPixelsSize);

    uint8_t* dstBase = dibPtr + sizeof(BITMAPINFOHEADER);
    for (int y = 0; y < height; ++y) {
        const uint8_t* srcRow = bgraData + static_cast<size_t>(y) * width * 4;
        uint8_t* dstRow = dstBase + static_cast<size_t>(height - 1 - y) * rowStride24;
        for (int x = 0; x < width; ++x) {
            uint8_t b = srcRow[x * 4 + 0];
            uint8_t g = srcRow[x * 4 + 1];
            uint8_t r = srcRow[x * 4 + 2];
            uint8_t a = srcRow[x * 4 + 3];
            if (a == 255) {
                dstRow[x * 3 + 0] = b;
                dstRow[x * 3 + 1] = g;
                dstRow[x * 3 + 2] = r;
            } else {
                const float fa = static_cast<float>(a) / 255.0f;
                const float inv = 1.0f - fa;
                dstRow[x * 3 + 0] = static_cast<uint8_t>(std::lround(b * fa + 255.0f * inv));
                dstRow[x * 3 + 1] = static_cast<uint8_t>(std::lround(g * fa + 255.0f * inv));
                dstRow[x * 3 + 2] = static_cast<uint8_t>(std::lround(r * fa + 255.0f * inv));
            }
        }
    }
    GlobalUnlock(hDib);

    HGLOBAL hPng = nullptr;
    if (hasPng) {
        hPng = GlobalAlloc(GMEM_MOVEABLE, pngBytes.size());
        if (hPng) {
            void* p = GlobalLock(hPng);
            if (p) {
                memcpy(p, pngBytes.data(), pngBytes.size());
                GlobalUnlock(hPng);
            } else {
                GlobalFree(hPng);
                hPng = nullptr;
            }
        }
    }

    if (!OpenClipboard(owner)) {
        GlobalFree(hDib);
        if (hPng) GlobalFree(hPng);
        return false;
    }

    EmptyClipboard();
    bool okAny = false;
    if (hPng) {
        UINT cfPng = RegisterClipboardFormatW(L"PNG");
        if (cfPng && SetClipboardData(cfPng, hPng)) {
            hPng = nullptr; // owned by clipboard now
            okAny = true;
        }
    }
    if (SetClipboardData(CF_DIB, hDib)) {
        hDib = nullptr; // owned by clipboard now
        okAny = true;
    }
    CloseClipboard();

    if (hDib) GlobalFree(hDib);
    if (hPng) GlobalFree(hPng);
    return okAny;
}

// -----------------------------------------------------------------------------
// Zero-Flash Offscreen Capture (3-Layer Bulletproof Mask + Depth Pipeline):
//   Pass 1: Beauty RGBA (4x MSAA + buffersOpaqueAlpha=false) -> exact hardware alpha
//           object mask for ALL models (pure-white curved surfaces, STEP colors, shading)
//           in ONE GPU pass with ZERO color-diff guesswork and ZERO linear/sRGB mismatch!
//   Pass 2: Single-batch Hardware Depth (GrayF -> Gray16 fallback) for perspective
//           outer line taper & internal overlap silhouettes (zero sRGB distortion!)
//   Pass 3: Self-calibrating explicit sRGB magenta fallback ONLY if both Alpha & Depth failed
// -----------------------------------------------------------------------------

struct ScopedHideHighlight {
    bool wasShown = false;
    ScopedHideHighlight() {
        if (!g_app.context.IsNull() && !g_app.highlightShape.IsNull() &&
            g_app.context->IsDisplayed(g_app.highlightShape)) {
            g_app.context->Erase(g_app.highlightShape, Standard_False);
            wasShown = true;
        }
    }
    ~ScopedHideHighlight() {
        if (wasShown && !g_app.context.IsNull() && !g_app.highlightShape.IsNull()) {
            g_app.context->Display(g_app.highlightShape, AIS_Shaded, -1, Standard_False);
        }
    }
};

static void ApplyViewportBackground(bool redrawView = false) {
    if (g_app.view.IsNull()) return;
    SafeInvoke([&]() {
        const ViewportBgSpec& sp = GetViewportBgSpec(g_app.bgPreset);
        if (!sp.isGradient) {
            Quantity_Color solidCol(sp.topR / 255.0, sp.topG / 255.0, sp.topB / 255.0, Quantity_TOC_sRGB);
            g_app.view->SetBgGradientStyle(Aspect_GFM_NONE, Standard_False);
            g_app.view->SetBackgroundColor(solidCol);
        } else {
            Quantity_Color topCol(sp.topR / 255.0, sp.topG / 255.0, sp.topB / 255.0, Quantity_TOC_sRGB);
            Quantity_Color botCol(sp.botR / 255.0, sp.botG / 255.0, sp.botB / 255.0, Quantity_TOC_sRGB);
            g_app.view->SetBgGradientColors(topCol, botCol, Aspect_GFM_VER, Standard_False);
        }
        if (redrawView) {
            g_app.view->Redraw();
        }
    });
}

static bool CaptureBeautyAndDepthNormal(
    int w, int h,
    float renderScale,
    std::vector<uint8_t>& outBeautyRGB,
    std::vector<float>& outInnerInk,
    std::vector<uint8_t>& outObjMask,
    std::vector<float>& outDepth01,
    std::vector<float>& outNormalZ,
    bool& outHasValidDepth,
    bool keepViewportBgForTranslucent = false,
    std::vector<uint8_t>* outTranslucentAlpha = nullptr)
{
    if (g_app.view.IsNull() || g_app.context.IsNull() || g_app.graphicDriver.IsNull() || w <= 2 || h <= 2) {
        return false;
    }

    ScopedHideHighlight hideHl;

    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    Quantity_Color whiteBg(kCanvasR / 255.0, kCanvasG / 255.0, kCanvasB / 255.0, Quantity_TOC_sRGB);

    // CRITICAL: Disable immediate screen redraws so ZERO intermediate frames ever flash on screen!
    bool prevImm = g_app.view->SetImmediateUpdate(Standard_False);
    // Ensure generous ZNear/ZFar margins so rotated curved models NEVER clip!
    g_app.view->ZFitAll(2.0);
    auto& rParams = g_app.view->ChangeRenderingParams();
    int prevMsaa = rParams.NbMsaaSamples;
    float prevFeather = rParams.LineFeather;
    unsigned int prevRes = rParams.Resolution;
    bool prevOpaqueAlpha = g_app.graphicDriver->ChangeOptions().buffersOpaqueAlpha;

    const float scaledScale = std::max(1.0f, renderScale);
    const unsigned int beautyRes = std::max(72u, static_cast<unsigned int>(std::lround(static_cast<float>(prevRes) * scaledScale)));
    const float beautyFeather = 1.25f * scaledScale;

    // Pass 1: Beauty RGBA Pass (4x MSAA + OCCT native GPU anti-aliased wide-line shader in ALL modes!)
    // When translucent parts are visible on an opaque viewport background, render directly onto the
    // real viewport background so OpenGL alpha-blends semi-transparent shells identically to Pure Viewer!
    g_app.graphicDriver->ChangeOptions().buffersOpaqueAlpha = false;
    if (keepViewportBgForTranslucent) {
        ApplyViewportBackground(false);
    } else {
        g_app.view->SetBgGradientStyle(Aspect_GFM_NONE, Standard_False);
        g_app.view->SetBackgroundColor(whiteBg);
    }
    rParams.NbMsaaSamples = 4;
    rParams.Resolution = beautyRes;
    rParams.LineFeather = beautyFeather;

    Image_PixMap colorImg;
    if (!colorImg.InitZero(Image_Format_RGBA, static_cast<size_t>(w), static_cast<size_t>(h))) {
        ApplyViewportBackground(false);
        g_app.graphicDriver->ChangeOptions().buffersOpaqueAlpha = prevOpaqueAlpha;
        rParams.Resolution = prevRes;
        rParams.LineFeather = prevFeather;
        rParams.NbMsaaSamples = prevMsaa;
        g_app.view->SetImmediateUpdate(prevImm);
        return false;
    }
    // SetTopDown(false) uses ONE fast batch glReadPixels; Image_PixMap::Row(y) still indexes top-down!
    colorImg.SetTopDown(false);

    V3d_ImageDumpOptions optsColor;
    optsColor.Width = w;
    optsColor.Height = h;
    optsColor.BufferType = Graphic3d_BT_RGBA;
    optsColor.ToAdjustAspect = true;

    bool okBeauty = g_app.view->ToPixMap(colorImg, optsColor);
    g_app.graphicDriver->ChangeOptions().buffersOpaqueAlpha = prevOpaqueAlpha;
    rParams.Resolution = prevRes;
    rParams.LineFeather = prevFeather;

    if (!okBeauty) {
        ApplyViewportBackground(false);
        rParams.NbMsaaSamples = prevMsaa;
        g_app.view->SetImmediateUpdate(prevImm);
        return false;
    }

    outBeautyRGB.resize(total * 3);
    outInnerInk.clear();
    outObjMask.assign(total, 0);
    size_t alphaMaskCount = 0;

    for (int y = 0; y < h; ++y) {
        const uint8_t* row = colorImg.Row(static_cast<size_t>(y));
        const size_t base = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 0; x < w; ++x) {
            const size_t idx = base + static_cast<size_t>(x);
            outBeautyRGB[idx * 3 + 0] = row[x * 4 + 0];
            outBeautyRGB[idx * 3 + 1] = row[x * 4 + 1];
            outBeautyRGB[idx * 3 + 2] = row[x * 4 + 2];
            if (row[x * 4 + 3] >= 128) {
                outObjMask[idx] = 1;
                ++alphaMaskCount;
            }
        }
    }
    // Only consider Pass 1 alpha mask usable as a fallback when Phong shading is active;
    // OCCT's Unlit shader can output alpha=0 on faces while writing alpha=255 on B-Rep lines!
    const bool hasValidAlphaMask = g_app.enableShading && (alphaMaskCount > 16 && alphaMaskCount + 16 < total);

    // Pass 2: Single-batch Hardware Depth Buffer (GrayF 32-bit float, with Gray16 16-bit fallback)
    // Authoritative primary object mask AND depth map: 100% invariant to Phong vs Unlit shading,
    // STEP colors, pure-white surfaces, and custom viewport backgrounds!
    outDepth01.assign(total, 1.0f);
    outNormalZ.assign(total, 1.0f);
    outHasValidDepth = false;
    bool gotDepthMask = false;

    auto tryReadHardwareDepth = [&](Image_Format fmt) -> bool {
        Image_PixMap depthImg;
        bool okD = false;
        SafeInvoke([&]() {
            rParams.NbMsaaSamples = 0;
            rParams.Resolution = 10u;
            if (depthImg.InitZero(fmt, static_cast<size_t>(w), static_cast<size_t>(h))) {
                depthImg.SetTopDown(false); // Single fast batch glReadPixels; Row(y) indexes top-down!
                V3d_ImageDumpOptions optsD;
                optsD.Width = w;
                optsD.Height = h;
                optsD.BufferType = Graphic3d_BT_Depth;
                optsD.TargetZLayerId = Graphic3d_ZLayerId_Default;
                optsD.IsSingleLayer = Standard_True;
                optsD.ToAdjustAspect = true;
                okD = g_app.view->ToPixMap(depthImg, optsD);
            }
        });
        if (!okD) return false;

        size_t nonBg = 0;
        float zMin = 1.0f, zMax = 0.0f;
        std::vector<float> tmpDepth(total, 1.0f);
        std::vector<uint8_t> tmpMask(total, 0);

        for (int y = 0; y < h; ++y) {
            const size_t base = static_cast<size_t>(y) * static_cast<size_t>(w);
            if (fmt == Image_Format_GrayF) {
                const float* row = reinterpret_cast<const float*>(depthImg.Row(static_cast<size_t>(y)));
                for (int x = 0; x < w; ++x) {
                    float z = row[x];
                    if (z >= 0.0f && z < 0.9999995f) {
                        tmpMask[base + static_cast<size_t>(x)] = 1;
                        tmpDepth[base + static_cast<size_t>(x)] = z;
                        if (z < zMin) zMin = z;
                        if (z > zMax) zMax = z;
                        ++nonBg;
                    }
                }
            } else {
                const uint16_t* row = reinterpret_cast<const uint16_t*>(depthImg.Row(static_cast<size_t>(y)));
                for (int x = 0; x < w; ++x) {
                    uint16_t raw = row[x];
                    if (raw < 65535u) {
                        float z = static_cast<float>(raw) / 65535.0f;
                        tmpMask[base + static_cast<size_t>(x)] = 1;
                        tmpDepth[base + static_cast<size_t>(x)] = z;
                        if (z < zMin) zMin = z;
                        if (z > zMax) zMax = z;
                        ++nonBg;
                    }
                }
            }
        }

        const bool hasDepthRange = (zMax - zMin) > 1e-6f;
        const bool depthHealthy = (nonBg > 0) && !(nonBg == total && !hasDepthRange);
        if (depthHealthy) {
            outObjMask = std::move(tmpMask);
            gotDepthMask = true;
            if (nonBg > 16 && nonBg + 16 < total && hasDepthRange) {
                outDepth01 = std::move(tmpDepth);
                outHasValidDepth = true;
            }
            return true;
        }
        return false;
    };

    const bool anyVisibleTrans = HasVisibleTranslucentPart();
    const bool needTransMatting = (outTranslucentAlpha != nullptr && !keepViewportBgForTranslucent && anyVisibleTrans);
    if (outTranslucentAlpha) outTranslucentAlpha->clear();

    // Pass 2a + 2b (ONLY for transparent-PNG export when translucent parts exist):
    // Read opaque-only depth BEFORE unsetting transparency, then run Black-and-White Difference Matting
    // so transparent PNGs preserve true semi-transparent glass alpha underneath the bold outer contour!
    if (needTransMatting) {
        if (!tryReadHardwareDepth(Image_Format_GrayF)) {
            tryReadHardwareDepth(Image_Format_Gray16);
        }
        const std::vector<uint8_t> opaqueOnlyMask = outObjMask;
        SafeInvoke([&]() {
            Quantity_Color blackBg(0.0, 0.0, 0.0, Quantity_TOC_sRGB);
            g_app.view->SetBgGradientStyle(Aspect_GFM_NONE, Standard_False);
            g_app.view->SetBackgroundColor(blackBg);
            rParams.NbMsaaSamples = 4;
            rParams.Resolution = beautyRes;
            rParams.LineFeather = beautyFeather;

            Image_PixMap blackImg;
            if (blackImg.InitZero(Image_Format_RGB, static_cast<size_t>(w), static_cast<size_t>(h))) {
                blackImg.SetTopDown(false);
                V3d_ImageDumpOptions optsB;
                optsB.Width = w;
                optsB.Height = h;
                optsB.BufferType = Graphic3d_BT_RGB;
                optsB.ToAdjustAspect = true;
                if (g_app.view->ToPixMap(blackImg, optsB)) {
                    outTranslucentAlpha->assign(total, 0);
                    for (int y = 0; y < h; ++y) {
                        const uint8_t* bRow = blackImg.Row(static_cast<size_t>(y));
                        const size_t base = static_cast<size_t>(y) * static_cast<size_t>(w);
                        for (int x = 0; x < w; ++x) {
                            const size_t idx = base + static_cast<size_t>(x);
                            if (opaqueOnlyMask[idx] != 0) {
                                (*outTranslucentAlpha)[idx] = 255;
                                continue;
                            }
                            const float wr = static_cast<float>(outBeautyRGB[idx * 3 + 0]);
                            const float wg = static_cast<float>(outBeautyRGB[idx * 3 + 1]);
                            const float wb = static_cast<float>(outBeautyRGB[idx * 3 + 2]);
                            const float br = static_cast<float>(bRow[x * 3 + 0]);
                            const float bg = static_cast<float>(bRow[x * 3 + 1]);
                            const float bb = static_cast<float>(bRow[x * 3 + 2]);
                            const float diff = ((wr - br) + (wg - bg) + (wb - bb)) / 3.0f;
                            const float alpha = std::clamp(1.0f - diff / 255.0f, 0.0f, 1.0f);
                            if (alpha > 0.015f) {
                                (*outTranslucentAlpha)[idx] = static_cast<uint8_t>(std::lround(alpha * 255.0f));
                                outBeautyRGB[idx * 3 + 0] = static_cast<uint8_t>(std::clamp(std::lround(br / alpha), 0l, 255l));
                                outBeautyRGB[idx * 3 + 1] = static_cast<uint8_t>(std::clamp(std::lround(bg / alpha), 0l, 255l));
                                outBeautyRGB[idx * 3 + 2] = static_cast<uint8_t>(std::clamp(std::lround(bb / alpha), 0l, 255l));
                            }
                        }
                    }
                }
            }
        });
    }

    // Pass 2: Full-model Hardware Depth Buffer INCLUDING translucent parts!
    // OpenGL transparent objects normally skip depth writes; temporarily forcing O(1) opaque aspect
    // during this offscreen depth-only pass guarantees outer silhouette lines wrap around semi-transparent
    // parts too (translucent != hidden!).
    {
        struct SavedTransRec {
            Handle(AIS_ColoredShape) ais;
            double trans = 0.0;
        };
        std::vector<SavedTransRec> tempOpaqueList;
        if (anyVisibleTrans) {
            SafeInvoke([&]() {
                for (auto& p : g_app.parts) {
                    if (!p.visible || p.aisShape.IsNull()) continue;
                    const double t = p.aisShape->Transparency();
                    if (t > 0.005) {
                        tempOpaqueList.push_back({p.aisShape, t});
                        g_app.context->UnsetTransparency(p.aisShape, Standard_False);
                    }
                }
            });
        }

        gotDepthMask = false;
        outHasValidDepth = false;
        if (!tryReadHardwareDepth(Image_Format_GrayF)) {
            tryReadHardwareDepth(Image_Format_Gray16);
        }

        if (!tempOpaqueList.empty()) {
            SafeInvoke([&]() {
                for (const auto& rec : tempOpaqueList) {
                    if (!rec.ais.IsNull()) {
                        g_app.context->SetTransparency(rec.ais, rec.trans, Standard_False);
                    }
                }
            });
        }
    }

    // Pass 3: Self-calibrating explicit sRGB chroma-key fallback ONLY if Hardware Depth failed
    // (and Pass 1 alpha cannot be trusted, e.g. Unlit shading or opaque-alpha driver)
    if (!gotDepthMask && !hasValidAlphaMask) {
        outObjMask.assign(total, 0);
        SafeInvoke([&]() {
            // Explicit Quantity_TOC_sRGB vivid magenta (sRGB ~242, 20, 242): ZERO linear/sRGB mismatch!
            Quantity_Color keyBg(0.95, 0.08, 0.95, Quantity_TOC_sRGB);
            g_app.view->SetBgGradientStyle(Aspect_GFM_NONE, Standard_False);
            g_app.view->SetBackgroundColor(keyBg);
            rParams.NbMsaaSamples = 0;
            rParams.Resolution = 10u;
            Image_PixMap maskImg;
            if (maskImg.InitZero(Image_Format_RGB, static_cast<size_t>(w), static_cast<size_t>(h))) {
                maskImg.SetTopDown(false);
                V3d_ImageDumpOptions optsM;
                optsM.Width = w;
                optsM.Height = h;
                optsM.BufferType = Graphic3d_BT_RGB;
                optsM.ToAdjustAspect = true;
                if (g_app.view->ToPixMap(maskImg, optsM)) {
                    // Self-calibrate exact rendered background RGB from magenta corner pixels
                    int bgR = 242, bgG = 20, bgB = 242;
                    const int corners[4][2] = {{0, 0}, {w - 1, 0}, {0, h - 1}, {w - 1, h - 1}};
                    for (const auto& c : corners) {
                        const uint8_t* crow = maskImg.Row(static_cast<size_t>(c[1]));
                        int cr = crow[c[0] * 3 + 0];
                        int cg = crow[c[0] * 3 + 1];
                        int cb = crow[c[0] * 3 + 2];
                        if (cr >= 190 && cg <= 70 && cb >= 190) {
                            bgR = cr;
                            bgG = cg;
                            bgB = cb;
                            break;
                        }
                    }
                    for (int y = 0; y < h; ++y) {
                        const uint8_t* row = maskImg.Row(static_cast<size_t>(y));
                        const size_t base = static_cast<size_t>(y) * static_cast<size_t>(w);
                        for (int x = 0; x < w; ++x) {
                            int r = row[x * 3 + 0];
                            int g = row[x * 3 + 1];
                            int b = row[x * 3 + 2];
                            bool isBg = (std::abs(r - bgR) <= 12 && std::abs(g - bgG) <= 12 && std::abs(b - bgB) <= 12);
                            outObjMask[base + static_cast<size_t>(x)] = isBg ? 0 : 1;
                        }
                    }
                }
            }
        });
    }

    // Restore user-selected viewport background, resolution, MSAA, alpha flag, and immediate-update state
    ApplyViewportBackground(false);
    g_app.graphicDriver->ChangeOptions().buffersOpaqueAlpha = prevOpaqueAlpha;
    rParams.Resolution = prevRes;
    rParams.LineFeather = prevFeather;
    rParams.NbMsaaSamples = prevMsaa;
    g_app.view->SetImmediateUpdate(prevImm);
    return true;
}

static int PickPartAtViewportPoint(int x, int y) {
    if (g_app.context.IsNull() || g_app.view.IsNull() || g_app.parts.empty() || g_app.aisToPartIdx.empty()) {
        return -1;
    }
    if (!g_app.hwndViewGL) return -1;
    RECT rc;
    GetClientRect(g_app.hwndViewGL, &rc);
    int w = static_cast<int>(rc.right - rc.left);
    int h = static_cast<int>(rc.bottom - rc.top);
    if (w <= 4 || h <= 4 || x < 0 || y < 0 || x >= w || y >= h) return -1;

    int hitIdx = -1;
    SafeInvoke([&]() {
        const Handle(StdSelect_ViewerSelector3d)& sel = g_app.context->MainSelector();
        if (sel.IsNull()) return;
        sel->SetPixelTolerance(4);
        sel->Pick(x, y, g_app.view);
        const Standard_Integer nb = sel->NbPicked();
        const int nParts = static_cast<int>(g_app.parts.size());
        for (Standard_Integer k = 1; k <= nb; ++k) {
            Handle(SelectMgr_EntityOwner) owner = sel->Picked(k);
            if (owner.IsNull() || !owner->HasSelectable()) continue;
            const SelectMgr_SelectableObject* rawObj = owner->Selectable().get();
            auto it = g_app.aisToPartIdx.find(rawObj);
            if (it != g_app.aisToPartIdx.end()) {
                int idx = it->second;
                if (idx >= 0 && idx < nParts && g_app.parts[static_cast<size_t>(idx)].visible) {
                    hitIdx = idx;
                    return;
                }
            }
        }
    });
    return hitIdx;
}

static void ApplySelectedPartOverlayToCompBGRA() {
    if (g_app.selectedParts.empty() || g_app.parts.empty() ||
        g_app.view.IsNull() || g_app.context.IsNull()) {
        return;
    }

    const int nParts = static_cast<int>(g_app.parts.size());
    BRep_Builder builder;
    TopoDS_Compound selComp;
    builder.MakeCompound(selComp);
    int selCount = 0;
    for (int idx : g_app.selectedParts) {
        if (idx >= 0 && idx < nParts && g_app.parts[static_cast<size_t>(idx)].visible &&
            !g_app.parts[static_cast<size_t>(idx)].shape.IsNull()) {
            builder.Add(selComp, g_app.parts[static_cast<size_t>(idx)].shape);
            ++selCount;
        }
    }
    if (selCount == 0) return;

    const int w = g_app.compWidth;
    const int h = g_app.compHeight;
    const size_t total = static_cast<size_t>(w) * static_cast<size_t>(h);
    if (w <= 4 || h <= 4 || g_app.compBGRA.size() != total * 4) {
        return;
    }

    // 1. Pick a vivid neon chroma-key color absent from cachedBeautyRGB (99.99% of CAD models match Magenta on 1st pass)
    struct KeyCol { int r, g, b; };
    const KeyCol cands[3] = {{255, 0, 255}, {0, 255, 255}, {0, 255, 0}};
    auto matchKey = [](int r, int g, int b, const KeyCol& k) -> bool {
        return std::abs(r - k.r) <= 32 && std::abs(g - k.g) <= 32 && std::abs(b - k.b) <= 32;
    };

    size_t candHits[3] = {0, 0, 0};
    if (!g_app.cachedBeautyRGB.empty()) {
        const size_t nPix = g_app.cachedBeautyRGB.size() / 3;
        for (size_t i = 0; i < nPix; ++i) {
            const int r = g_app.cachedBeautyRGB[i * 3 + 0];
            const int g = g_app.cachedBeautyRGB[i * 3 + 1];
            const int b = g_app.cachedBeautyRGB[i * 3 + 2];
            if (matchKey(r, g, b, cands[0])) ++candHits[0];
            if (matchKey(r, g, b, cands[1])) ++candHits[1];
            if (matchKey(r, g, b, cands[2])) ++candHits[2];
        }
    }

    int bestIdx = 0;
    if (candHits[1] < candHits[bestIdx]) bestIdx = 1;
    if (candHits[2] < candHits[bestIdx]) bestIdx = 2;
    int secondIdx = (bestIdx == 0) ? 1 : 0;
    const bool needTwoPass = (candHits[bestIdx] > 0);

    // 2. Render ONLY the selected part(s) with negative polygon offset ON TOP OF the intact full scene!
    //    - Zero erasing/re-displaying of the other 1,170 parts (instant!)
    //    - Zero AutoZFit ZNear/ZFar mismatch!
    //    - 100% exact OpenGL hardware Z-buffer occlusion by any part physically in front!
    std::vector<uint8_t> rawSel(total, 0);
    bool gotMask = false;

    SafeInvoke([&]() {
        ScopedHideHighlight hideHl;
        const Standard_Boolean prevImm = g_app.view->SetImmediateUpdate(Standard_False);
        Graphic3d_RenderingParams& rParams = g_app.view->ChangeRenderingParams();
        const int prevMsaa = rParams.NbMsaaSamples;
        const unsigned int prevRes = rParams.Resolution;

        Handle(AIS_Shape) selMaskShape = new AIS_Shape(selComp);
        Handle(Prs3d_Drawer) md = selMaskShape->Attributes();
        md->SetAutoTriangulation(Standard_False);
        md->SetFaceBoundaryDraw(Standard_False);
        md->SetupOwnShadingAspect();

        auto renderKeyPass = [&](const KeyCol& k, std::vector<uint8_t>& outBits) -> bool {
            if (!md->ShadingAspect().IsNull() && !md->ShadingAspect()->Aspect().IsNull()) {
                auto asp = md->ShadingAspect()->Aspect();
                Quantity_Color keyCol(k.r / 255.0, k.g / 255.0, k.b / 255.0, Quantity_TOC_sRGB);
                asp->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);
                asp->SetFaceCulling(Graphic3d_TypeOfBackfacingModel_DoubleSided);
                // Normal parts use Fill offset (+1.6, +4.0) and B-Rep lines use (0, 0).
                // (-1.5, -3.0) wins cleanly over its own triangles/edges while losing to any part in front!
                asp->SetPolygonOffsets(Aspect_POM_Fill, -1.5f, -3.0f);
                asp->SetDistinguishOff();
                asp->SetInteriorColor(keyCol);
                asp->SetBackInteriorColor(keyCol);
                Graphic3d_MaterialAspect mat(Graphic3d_NameOfMaterial_Plastered);
                mat.SetMaterialType(Graphic3d_MATERIAL_ASPECT);
                mat.SetAmbientColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
                mat.SetDiffuseColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
                mat.SetSpecularColor(Quantity_Color(0.0, 0.0, 0.0, Quantity_TOC_RGB));
                mat.SetEmissiveColor(Quantity_Color(0.0, 0.0, 0.0, Quantity_TOC_RGB));
                asp->SetFrontMaterial(mat);
                asp->SetBackMaterial(mat);
            }
            if (!g_app.context->IsDisplayed(selMaskShape)) {
                g_app.context->Display(selMaskShape, AIS_Shaded, -1, Standard_False);
            } else {
                selMaskShape->SynchronizeAspects();
            }

            rParams.NbMsaaSamples = 0;
            rParams.Resolution = 10u;
            g_app.view->ZFitAll(2.0);

            Image_PixMap maskImg;
            if (!maskImg.InitZero(Image_Format_RGB, static_cast<size_t>(w), static_cast<size_t>(h))) {
                return false;
            }
            maskImg.SetTopDown(false);
            V3d_ImageDumpOptions opts;
            opts.Width = w;
            opts.Height = h;
            opts.BufferType = Graphic3d_BT_RGB;
            opts.ToAdjustAspect = true;
            if (!g_app.view->ToPixMap(maskImg, opts)) return false;

            outBits.assign(total, 0);
            size_t hitCount = 0;
            for (int y = 0; y < h; ++y) {
                const uint8_t* row = maskImg.Row(static_cast<size_t>(y));
                const size_t base = static_cast<size_t>(y) * static_cast<size_t>(w);
                for (int x = 0; x < w; ++x) {
                    if (matchKey(row[x * 3 + 0], row[x * 3 + 1], row[x * 3 + 2], k)) {
                        outBits[base + static_cast<size_t>(x)] = 1;
                        ++hitCount;
                    }
                }
            }
            return hitCount > 0;
        };

        if (renderKeyPass(cands[bestIdx], rawSel)) {
            gotMask = true;
            if (needTwoPass) {
                std::vector<uint8_t> secondBits;
                if (renderKeyPass(cands[secondIdx], secondBits)) {
                    size_t both = 0;
                    for (size_t i = 0; i < total; ++i) {
                        rawSel[i] = (rawSel[i] && secondBits[i]) ? 1 : 0;
                        if (rawSel[i]) ++both;
                    }
                    gotMask = (both > 0);
                }
            }
        }

        g_app.context->Remove(selMaskShape, Standard_False);
        rParams.NbMsaaSamples = prevMsaa;
        rParams.Resolution = prevRes;
        g_app.view->SetImmediateUpdate(prevImm);
    });

    if (!gotMask) return;

    // Downsample full-scene object mask so dilation never spills onto background
    const int ss = std::max(1, g_app.cachedSS);
    const int rw = g_app.cachedRenderW;
    const int rh = g_app.cachedRenderH;
    const bool hasFullMask =
        rw == w * ss && rh == h * ss &&
        g_app.cachedObjMask.size() == static_cast<size_t>(rw) * static_cast<size_t>(rh);

    std::vector<uint8_t> modelMask1x(total, 0);
    for (int y = 0; y < h; ++y) {
        const size_t rowBase = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 0; x < w; ++x) {
            uint8_t onModel = 0;
            if (hasFullMask) {
                for (int sy = 0; sy < ss && !onModel; ++sy) {
                    const size_t rRow = static_cast<size_t>(y * ss + sy) * static_cast<size_t>(rw);
                    for (int sx = 0; sx < ss; ++sx) {
                        if (g_app.cachedObjMask[rRow + static_cast<size_t>(x * ss + sx)]) {
                            onModel = 1;
                            break;
                        }
                    }
                }
            } else {
                onModel = 1;
            }
            modelMask1x[rowBase + static_cast<size_t>(x)] = onModel;
        }
    }

    // 3. Morphological closing (dilate 2px -> erode 2px within model pixels) heals any
    //    coplanar Z-fighting micro-stripes, followed by 1px opening to strip isolated 1px speckles!
    std::vector<uint8_t> tmp(total, 0);
    std::vector<uint8_t> cleanSel(total, 0);

    for (int y = 0; y < h; ++y) {
        const size_t rowBase = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 0; x < w; ++x) {
            const size_t idx = rowBase + static_cast<size_t>(x);
            if (!modelMask1x[idx]) continue;
            uint8_t hit = 0;
            for (int dy = -2; dy <= 2 && !hit; ++dy) {
                int ny = y + dy;
                if (ny < 0 || ny >= h) continue;
                const size_t nRow = static_cast<size_t>(ny) * static_cast<size_t>(w);
                for (int dx = -2; dx <= 2; ++dx) {
                    int nx = x + dx;
                    if (nx < 0 || nx >= w) continue;
                    if (rawSel[nRow + static_cast<size_t>(nx)]) {
                        hit = 1;
                        break;
                    }
                }
            }
            tmp[idx] = hit;
        }
    }

    for (int y = 0; y < h; ++y) {
        const size_t rowBase = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 0; x < w; ++x) {
            const size_t idx = rowBase + static_cast<size_t>(x);
            if (!tmp[idx]) continue;
            uint8_t allHit = 1;
            for (int dy = -2; dy <= 2 && allHit; ++dy) {
                int ny = y + dy;
                if (ny < 0 || ny >= h) { allHit = 0; break; }
                const size_t nRow = static_cast<size_t>(ny) * static_cast<size_t>(w);
                for (int dx = -2; dx <= 2; ++dx) {
                    int nx = x + dx;
                    if (nx < 0 || nx >= w || !tmp[nRow + static_cast<size_t>(nx)]) {
                        allHit = 0;
                        break;
                    }
                }
            }
            cleanSel[idx] = allHit;
        }
    }

    std::fill(tmp.begin(), tmp.end(), 0);
    for (int y = 1; y < h - 1; ++y) {
        const size_t rowBase = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 1; x < w - 1; ++x) {
            const size_t idx = rowBase + static_cast<size_t>(x);
            if (cleanSel[idx] && cleanSel[idx - 1] && cleanSel[idx + 1] &&
                cleanSel[idx - static_cast<size_t>(w)] && cleanSel[idx + static_cast<size_t>(w)]) {
                tmp[idx] = 1;
            }
        }
    }
    std::fill(cleanSel.begin(), cleanSel.end(), 0);
    for (int y = 1; y < h - 1; ++y) {
        const size_t rowBase = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 1; x < w - 1; ++x) {
            const size_t idx = rowBase + static_cast<size_t>(x);
            if (tmp[idx] || tmp[idx - 1] || tmp[idx + 1] ||
                tmp[idx - static_cast<size_t>(w)] || tmp[idx + static_cast<size_t>(w)]) {
                cleanSel[idx] = 1;
            }
        }
    }

    // 4. Draw crisp 2px orange outline ONLY along clean selection boundary + gentle translucent tint inside
    for (int y = 0; y < h; ++y) {
        const size_t rowBase = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 0; x < w; ++x) {
            const size_t idx = rowBase + static_cast<size_t>(x);
            if (!cleanSel[idx]) continue;

            bool isEdge = (x <= 1 || y <= 1 || x >= w - 2 || y >= h - 2);
            if (!isEdge) {
                if (!cleanSel[idx - 1] || !cleanSel[idx + 1] ||
                    !cleanSel[idx - static_cast<size_t>(w)] ||
                    !cleanSel[idx + static_cast<size_t>(w)] ||
                    !cleanSel[idx - 2] || !cleanSel[idx + 2] ||
                    !cleanSel[idx - static_cast<size_t>(w) * 2] ||
                    !cleanSel[idx + static_cast<size_t>(w) * 2]) {
                    isEdge = true;
                }
            }

            uint8_t* px = &g_app.compBGRA[idx * 4];
            if (isEdge) {
                // Vivid signature orange outline (#F25C19 -> B=25, G=92, R=242)
                px[0] = static_cast<uint8_t>((px[0] * 22 + 25 * 78) / 100);
                px[1] = static_cast<uint8_t>((px[1] * 22 + 92 * 78) / 100);
                px[2] = static_cast<uint8_t>((px[2] * 22 + 242 * 78) / 100);
            } else {
                // Soft translucent warm peach wash (#FF8844 -> B=68, G=136, R=255) preserving dark ink lines
                px[0] = static_cast<uint8_t>((px[0] * 80 + 68 * 20) / 100);
                px[1] = static_cast<uint8_t>((px[1] * 80 + 136 * 20) / 100);
                px[2] = static_cast<uint8_t>((px[2] * 80 + 255 * 20) / 100);
            }
        }
    }
}

static void SyncLiveSelectionHighlight(bool redrawView = true) {
    if (g_app.context.IsNull()) return;
    SafeInvoke([&]() {
        if (!g_app.highlightShape.IsNull()) {
            g_app.context->Remove(g_app.highlightShape, Standard_False);
            g_app.highlightShape.Nullify();
        }
        if (!g_app.lineArtMode && !g_app.measureMode && !g_app.selectedParts.empty() && !g_app.parts.empty()) {
            BRep_Builder b;
            TopoDS_Compound selComp;
            b.MakeCompound(selComp);
            int count = 0;
            const int n = static_cast<int>(g_app.parts.size());
            for (int idx : g_app.selectedParts) {
                if (idx >= 0 && idx < n && g_app.parts[static_cast<size_t>(idx)].visible &&
                    !g_app.parts[static_cast<size_t>(idx)].shape.IsNull()) {
                    b.Add(selComp, g_app.parts[static_cast<size_t>(idx)].shape);
                    ++count;
                }
            }
            if (count > 0) {
                g_app.highlightShape = new AIS_Shape(selComp);
                Handle(Prs3d_Drawer) hd = g_app.highlightShape->Attributes();
                hd->SetAutoTriangulation(Standard_False);
                hd->SetFaceBoundaryDraw(Standard_False);
                hd->SetupOwnShadingAspect();
                if (!hd->ShadingAspect().IsNull() && !hd->ShadingAspect()->Aspect().IsNull()) {
                    auto asp = hd->ShadingAspect()->Aspect();
                    Quantity_Color orgCol(0.95, 0.36, 0.10, Quantity_TOC_sRGB);
                    asp->SetShadingModel(Graphic3d_TypeOfShadingModel_Unlit);
                    asp->SetFaceCulling(Graphic3d_TypeOfBackfacingModel_DoubleSided);
                    asp->SetPolygonOffsets(Aspect_POM_Fill, -1.5f, -3.0f);
                    asp->SetDistinguishOff();
                    asp->SetInteriorColor(orgCol);
                    asp->SetBackInteriorColor(orgCol);
                    Graphic3d_MaterialAspect mat(Graphic3d_NameOfMaterial_Plastered);
                    mat.SetMaterialType(Graphic3d_MATERIAL_ASPECT);
                    mat.SetAmbientColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
                    mat.SetDiffuseColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
                    mat.SetTransparency(0.62f);
                    asp->SetFrontMaterial(mat);
                    asp->SetBackMaterial(mat);
                }
                // Selection mode -1: purely visual overlay, never builds BVH or interferes with picking!
                g_app.context->Display(g_app.highlightShape, AIS_Shaded, -1, Standard_False);
            }
        }
        if (redrawView && !g_app.view.IsNull()) {
            g_app.view->Redraw();
        }
    });
}

static void HideCompositeOverlay() {
    g_app.hasComposite = false;
    if (g_app.hwndViewComp && IsWindowVisible(g_app.hwndViewComp)) {
        ShowWindow(g_app.hwndViewComp, SW_HIDE);
    }
}

static void UpdateCompositeView();

static void RecompositeFromCache(const std::wstring& doneLabel = L"") {
    if (!g_app.lineArtMode) {
        HideCompositeOverlay();
        SyncLiveSelectionHighlight(true);
        if (!doneLabel.empty() && !g_app.isLoading.load()) {
            SetStatusBadge(false, doneLabel, false);
            if (g_app.hwndPanel) InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
        }
        return;
    }

    if (g_app.compWidth <= 0 || g_app.compHeight <= 0 ||
        g_app.cachedRenderW <= 0 || g_app.cachedRenderH <= 0 ||
        g_app.cachedBeautyRGB.empty() || g_app.cachedObjMask.empty()) {
        UpdateCompositeView();
        return;
    }

    const int rw = g_app.cachedRenderW;
    const int rh = g_app.cachedRenderH;
    const float ssF = static_cast<float>(std::max(1, g_app.cachedSS));

    if (g_app.cachedOuterDist.empty()) {
        ComputeOuterSilhouetteData(
            rw, rh,
            g_app.cachedObjMask,
            g_app.cachedOuterDist, g_app.cachedOuterNearest, g_app.cachedOuterSeeds);
        g_app.cachedOuterWeightValid = false;
    }

    if (!g_app.cachedOuterWeightValid || g_app.cachedOuterWeightStyle != g_app.outerStyle) {
        ComputeOuterStyleWeights(
            rw, rh,
            g_app.cachedObjMask, g_app.cachedDepth01, g_app.cachedHasValidDepth,
            g_app.cachedOuterSeeds, g_app.outerStyle,
            g_app.cachedOuterWeight);
        g_app.cachedOuterWeightStyle = g_app.outerStyle;
        g_app.cachedOuterWeightValid = true;
    }

    // Always composite directly from OCCT's native GPU 4x MSAA wide-line beauty pass (ZERO CPU EDT dashing!)
    if (g_app.cachedSS == 2 && rw == g_app.compWidth * 2 && rh == g_app.compHeight * 2) {
        std::vector<uint8_t> hiBGRA;
        CompositeLineArtBGRA(
            rw, rh,
            true,
            g_app.cachedBeautyRGB,
            g_app.cachedInnerInk, g_app.cachedInnerDist,
            g_app.cachedObjMask,
            g_app.cachedOuterDist, g_app.cachedOuterNearest, g_app.cachedOuterWeight,
            false, g_app.cachedIntSilDist,
            g_app.outerWidth * ssF, g_app.innerWidth * ssF,
            1.0f,
            false, hiBGRA,
            false,
            g_app.cachedBeautyHasActualBg);
        DownsampleBGRA2x(g_app.compWidth, g_app.compHeight, hiBGRA, g_app.compBGRA);
    } else {
        CompositeLineArtBGRA(
            rw, rh,
            true,
            g_app.cachedBeautyRGB,
            g_app.cachedInnerInk, g_app.cachedInnerDist,
            g_app.cachedObjMask,
            g_app.cachedOuterDist, g_app.cachedOuterNearest, g_app.cachedOuterWeight,
            false, g_app.cachedIntSilDist,
            g_app.outerWidth, g_app.innerWidth,
            1.0f,
            false, g_app.compBGRA,
            false,
            g_app.cachedBeautyHasActualBg);
    }

    // Viewport-only warm orange highlight for all selected 3D parts (never baked into PNG/Copy!)
    ApplySelectedPartOverlayToCompBGRA();

    g_app.hasComposite = true;
    if (g_app.hwndViewComp) {
        SetWindowPos(g_app.hwndViewComp, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOACTIVATE);
        if (g_app.hwndBgBar && IsWindowVisible(g_app.hwndBgBar)) {
            SetWindowPos(g_app.hwndBgBar, HWND_TOP, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
        if (g_app.hwndQuickBar && IsWindowVisible(g_app.hwndQuickBar)) {
            SetWindowPos(g_app.hwndQuickBar, HWND_TOP, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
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

    // Pure STEP Viewer mode: stay 100% on live hardware OpenGL (zero CPU silhouette overhead!)
    if (!g_app.lineArtMode) {
        HideCompositeOverlay();
        SafeInvoke([&]() {
            auto& rp = g_app.view->ChangeRenderingParams();
            if (rp.NbMsaaSamples != 4) rp.NbMsaaSamples = 4;
            SyncLiveSelectionHighlight(false);
            g_app.view->Redraw();
        });
        if (!g_app.isLoading.load()) {
            SetStatusBadge(false, L"純瀏覽模式｜極速 3D 檢視", true);
        }
        return;
    }

    // Make sure live-only highlight shape is removed when returning to Line-Art composite mode
    if (!g_app.highlightShape.IsNull() && !g_app.context.IsNull()) {
        SafeInvoke([&]() {
            g_app.context->Remove(g_app.highlightShape, Standard_False);
            g_app.highlightShape.Nullify();
        });
    }

    RECT rc;
    GetClientRect(g_app.hwndViewGL, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 4 || h <= 4) return;

    // 2x2 SSAA (+ 4x MSAA = 16x effective anti-aliasing!) for razor-sharp, silky-smooth line art
    int ss = (w <= 1700 && h <= 1200) ? 2 : 1;
    int rw = w * ss;
    int rh = h * ss;

    auto t0 = std::chrono::steady_clock::now();
    if (!g_app.isLoading.load()) {
        SetStatusBadge(true, L"正在運算高畫質輪廓...", true);
    }

    const bool anyTrans = HasVisibleTranslucentPart();
    bool captured = false;
    bool safeOk = SafeInvoke([&]() {
        captured = CaptureBeautyAndDepthNormal(
            rw, rh, static_cast<float>(ss),
            g_app.cachedBeautyRGB, g_app.cachedInnerInk,
            g_app.cachedObjMask, g_app.cachedDepth01, g_app.cachedNormalZ,
            g_app.cachedHasValidDepth,
            anyTrans);
    });

    // Safe 1x fallback if VRAM is tight on an unusually huge viewport
    if ((!safeOk || !captured) && ss == 2) {
        ss = 1;
        rw = w;
        rh = h;
        safeOk = SafeInvoke([&]() {
            captured = CaptureBeautyAndDepthNormal(
                rw, rh, 1.0f,
                g_app.cachedBeautyRGB, g_app.cachedInnerInk,
                g_app.cachedObjMask, g_app.cachedDepth01, g_app.cachedNormalZ,
                g_app.cachedHasValidDepth,
                anyTrans);
        });
    }

    if (!safeOk || !captured) {
        HideCompositeOverlay();
        SafeInvoke([&]() {
            if (!g_app.view.IsNull()) g_app.view->Redraw();
        });
        if (!g_app.isLoading.load()) {
            SetStatusBadge(false, L"已就緒（即時模式）", true);
        }
        return;
    }

    g_app.compWidth = w;
    g_app.compHeight = h;
    g_app.cachedRenderW = rw;
    g_app.cachedRenderH = rh;
    g_app.cachedSS = ss;
    g_app.cachedCapturedInnerW = g_app.innerWidth;
    g_app.cachedUsedColorOrShade = true;
    g_app.cachedBeautyHasActualBg = anyTrans;
    g_app.cachedOuterDist.clear();
    g_app.cachedOuterWeightValid = false;
    g_app.cachedInnerDist.clear();

    SafeInvoke([&]() {
        RecompositeFromCache();
    });

    auto t1 = std::chrono::steady_clock::now();
    long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    if (!g_app.isLoading.load()) {
        std::wostringstream oss;
        oss << L"已完成｜高畫質輪廓 (" << ms << L" ms)";
        SetStatusBadge(false, oss.str(), true);
    }
}

static void ScheduleRecomposite(UINT delayMs = 140) {
    if (g_app.hwndViewGL) {
        SetTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE, delayMs, nullptr);
    }
}

// -----------------------------------------------------------------------------
// Studio Soft Lighting & OCCT Shape Appearance (STEP Colors + Soft Shading)
// -----------------------------------------------------------------------------

static void SetupSoftStudioLights() {
    if (g_app.viewer.IsNull()) return;
    // Soft high-key industrial design clay/studio lighting (sculptural, never harsh black shadows)
    Handle(V3d_AmbientLight) amb = new V3d_AmbientLight(Quantity_Color(0.58, 0.58, 0.58, Quantity_TOC_RGB));
    Handle(V3d_DirectionalLight) key = new V3d_DirectionalLight(
        gp_Dir(0.55, 0.45, -0.70), Quantity_Color(0.52, 0.51, 0.49, Quantity_TOC_RGB), true);
    Handle(V3d_DirectionalLight) fill = new V3d_DirectionalLight(
        gp_Dir(-0.65, -0.30, -0.50), Quantity_Color(0.24, 0.25, 0.27, Quantity_TOC_RGB), true);
    g_app.viewer->AddLight(amb);
    g_app.viewer->AddLight(key);
    g_app.viewer->AddLight(fill);
    g_app.viewer->SetLightOn();
}

static void ConfigureAspectSurface(const Handle(Graphic3d_AspectFillArea3d)& asp, const Quantity_Color& col, bool shaded) {
    if (asp.IsNull()) return;
    asp->SetShadingModel(shaded ? Graphic3d_TypeOfShadingModel_Phong : Graphic3d_TypeOfShadingModel_Unlit);
    // Double-sided rendering guarantees curved surface quilts, thin shells, and STEP solids
    // with inverted face orientations are NEVER backface-culled when rotated!
    asp->SetFaceCulling(Graphic3d_TypeOfBackfacingModel_DoubleSided);
    // Goldilocks CAD polygon offset (1.6, 4.0): units=4.0 (~0.0002mm) completely eliminates dashed
    // edge z-fighting on zoomed-in flat/curved faces, while factor=1.6 keeps thin walls from bleeding!
    asp->SetPolygonOffsets(Aspect_POM_Fill, 1.6f, 4.0f);
    // CRITICAL: Prs3d_ShadingAspect initializes InteriorColor & BackInteriorColor to Brass.AmbientColor()
    // (coffee brown RGB 84,57,7)! And Graphic3d_MATERIAL_ASPECT multiplies material ambient/diffuse by
    // InteriorColor. Always set BOTH InteriorColor/BackInteriorColor AND clean neutral Plastered materials
    // in ALL modes so Brass brown can NEVER leak through when toggling STEP colors or soft shading!
    asp->SetDistinguishOff();
    const Quantity_ColorRGBA colRgba(col, 1.0f);
    asp->SetInteriorColor(colRgba);
    asp->SetBackInteriorColor(colRgba);

    Graphic3d_MaterialAspect mat(Graphic3d_NameOfMaterial_Plastered);
    mat.SetMaterialType(Graphic3d_MATERIAL_ASPECT);
    mat.SetAmbientColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
    mat.SetDiffuseColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
    mat.SetSpecularColor(Quantity_Color(0.14, 0.14, 0.14, Quantity_TOC_RGB));
    mat.SetEmissiveColor(Quantity_Color(0.0, 0.0, 0.0, Quantity_TOC_RGB));
    mat.SetTransparency(0.0f);
    mat.SetShininess(0.18f);
    asp->SetFrontMaterial(mat);
    asp->SetBackMaterial(mat);
}

static void BindColorsToParts() {
    for (auto& p : g_app.parts) {
        p.hasBaseColor = false;
        p.baseColor = Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB);
        p.localColors.clear();
    }
    if (g_app.stepColors.empty() || g_app.parts.empty()) return;

    std::unordered_map<const TopoDS_TShape*, std::vector<size_t>> colorByTShape;
    colorByTShape.reserve(g_app.stepColors.size() * 2);
    for (size_t i = 0; i < g_app.stepColors.size(); ++i) {
        const TopoDS_Shape& s = g_app.stepColors[i].first;
        if (!s.IsNull() && !s.TShape().IsNull()) {
            colorByTShape[s.TShape().get()].push_back(i);
        }
    }
    if (colorByTShape.empty()) return;

    auto findColor = [&](const TopoDS_Shape& s, Quantity_Color& outCol) -> bool {
        if (s.IsNull() || s.TShape().IsNull()) return false;
        auto it = colorByTShape.find(s.TShape().get());
        if (it == colorByTShape.end()) return false;
        // Prefer exact (TShape + Location) match for repeated assembly instances
        for (size_t ci : it->second) {
            if (g_app.stepColors[ci].first.IsSame(s)) {
                outCol = g_app.stepColors[ci].second;
                return true;
            }
        }
        // Fallback to TShape match (covers WorkSession colors where location is identity)
        outCol = g_app.stepColors[it->second.front()].second;
        return true;
    };

    constexpr size_t kMaxLocalColorsPerPart = 512;
    const TopAbs_ShapeEnum subTypes[3] = {TopAbs_SOLID, TopAbs_SHELL, TopAbs_FACE};

    for (auto& p : g_app.parts) {
        if (p.shape.IsNull()) continue;
        Quantity_Color col;
        if (findColor(p.shape, col)) {
            p.hasBaseColor = true;
            p.baseColor = col;
        }
        const TopoDS_TShape* rootTS = p.shape.TShape().get();
        std::unordered_set<const TopoDS_TShape*> seenSub;
        for (TopAbs_ShapeEnum st : subTypes) {
            for (TopExp_Explorer exp(p.shape, st); exp.More(); exp.Next()) {
                if (p.localColors.size() >= kMaxLocalColorsPerPart) break;
                const TopoDS_Shape& sub = exp.Current();
                if (sub.IsNull() || sub.TShape().IsNull()) continue;
                const TopoDS_TShape* ts = sub.TShape().get();
                if (ts == rootTS) continue;
                if (findColor(sub, col)) {
                    if (seenSub.insert(ts).second) {
                        p.localColors.emplace_back(sub, col);
                    }
                }
            }
            if (p.localColors.size() >= kMaxLocalColorsPerPart) break;
        }
    }
}

static void ConfigurePartAppearance(PartEntry& p, bool& outNeedRedisplay, bool isGhostContext = false) {
    outNeedRedisplay = false;
    if (p.aisShape.IsNull()) return;

    const Quantity_Color whiteCol(kCanvasR / 255.0, kCanvasG / 255.0, kCanvasB / 255.0, Quantity_TOC_RGB);
    const Quantity_Color clayWhite(0.95, 0.94, 0.92, Quantity_TOC_RGB);
    const Quantity_Color ghostCol(0.66, 0.70, 0.76, Quantity_TOC_RGB);
    const Quantity_Color glassCol(0.75, 0.80, 0.86, Quantity_TOC_RGB);
    const Quantity_Color& fallbackCol = p.userTransparent
                                            ? glassCol
                                            : (g_app.enableShading ? clayWhite : whiteCol);
    const Quantity_Color& partBaseCol = isGhostContext
                                            ? ghostCol
                                            : ((g_app.showStepColors && p.hasBaseColor) ? p.baseColor : fallbackCol);

    // Line-Art mode uses exact innerWidth slider; Pure STEP Viewer uses crisp 1.0px CAD edges;
    // Translucent parts (ghost context or user-toggled translucent shell) hide heavy dark B-Rep
    // wireframes and keep smooth shaded glass appearance so internal parts remain razor clear!
    const bool isTranslucent = isGhostContext || p.userTransparent;
    const float glLineW = g_app.lineArtMode ? std::max(0.5f, g_app.innerWidth) : 1.0f;
    const bool drawBRepEdges = isTranslucent ? false : (g_app.lineArtMode ? (g_app.innerWidth > 0.05f) : true);

    Handle(Prs3d_Drawer) drawer = p.aisShape->Attributes();
    drawer->SetAutoTriangulation(Standard_False);
    drawer->SetupOwnShadingAspect();
    if (!drawer->ShadingAspect().IsNull()) {
        ConfigureAspectSurface(drawer->ShadingAspect()->Aspect(), partBaseCol, isTranslucent ? true : g_app.enableShading);
    }

    drawer->SetFaceBoundaryDraw(drawBRepEdges ? Standard_True : Standard_False);
    drawer->SetFaceBoundaryUpperContinuity(GeomAbs_CN);
    drawer->SetupOwnFaceBoundaryAspect();
    drawer->SetFaceBoundaryAspect(new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, glLineW));
    drawer->SetWireAspect(new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, glLineW));
    drawer->SetFreeBoundaryAspect(new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, glLineW));
    drawer->SetUnFreeBoundaryAspect(new Prs3d_LineAspect(Quantity_NOC_BLACK, Aspect_TOL_SOLID, glLineW));

    const bool wantCustom = (!isGhostContext && g_app.showStepColors && !p.localColors.empty());
    if (p.hadCustomAspects || wantCustom) {
        p.aisShape->ClearCustomAspects();
        if (wantCustom) {
            for (const auto& kv : p.localColors) {
                if (kv.first.IsNull()) continue;
                Handle(AIS_ColoredDrawer) subD = p.aisShape->CustomAspects(kv.first);
                if (!subD.IsNull()) {
                    subD->SetupOwnShadingAspect(drawer);
                    if (!subD->ShadingAspect().IsNull()) {
                        ConfigureAspectSurface(subD->ShadingAspect()->Aspect(), kv.second, p.userTransparent ? true : g_app.enableShading);
                    }
                }
            }
        }
        outNeedRedisplay = true;
    }

    const double curTrans = p.aisShape->Transparency();
    const double targetTrans = isGhostContext ? 0.68 : (p.userTransparent ? 0.58 : 0.0);
    if (targetTrans > 0.005) {
        if (std::fabs(curTrans - targetTrans) > 0.02) {
            p.aisShape->SetTransparency(targetTrans);
            outNeedRedisplay = true;
        }
    } else if (curTrans > 0.005) {
        p.aisShape->UnsetTransparency();
        outNeedRedisplay = true;
    }

    if (p.hadFaceBoundaryDraw != drawBRepEdges || std::fabs(p.appliedLineW - glLineW) > 0.01f) {
        outNeedRedisplay = true;
    }

    p.hadCustomAspects = wantCustom;
    p.hadFaceBoundaryDraw = drawBRepEdges;
    p.appliedLineW = glLineW;
    p.appearanceDirty = false;
}

static void ApplyShapeAppearance(bool recomputeGeometry, bool updateComposite) {
    if (g_app.context.IsNull() || g_app.parts.empty()) return;

    SafeInvoke([&]() {
        if (!g_app.view.IsNull()) {
            g_app.view->SetShadingModel(
                g_app.enableShading ? Graphic3d_TypeOfShadingModel_Phong : Graphic3d_TypeOfShadingModel_Unlit);
            g_app.view->SetComputedMode(Standard_False);
            g_app.view->Camera()->SetProjectionType(
                g_app.usePerspective
                    ? Graphic3d_Camera::Projection_Perspective
                    : Graphic3d_Camera::Projection_Orthographic);
            g_app.view->ZFitAll(2.0);
        }

        // Only update currently visible parts immediately; hidden parts update lazily when next shown!
        bool showedWait = false;
        HCURSOR prevCur = nullptr;
        const int nParts = static_cast<int>(g_app.parts.size());
        for (int i = 0; i < nParts; ++i) {
            auto& p = g_app.parts[static_cast<size_t>(i)];
            if (p.aisShape.IsNull()) continue;
            if (!p.displayed) {
                p.appearanceDirty = true;
                continue;
            }
            const bool isGhost = g_app.measureMode && !g_app.measureWholeAsm &&
                                 (std::find(g_app.measureTargetParts.begin(), g_app.measureTargetParts.end(), i) ==
                                  g_app.measureTargetParts.end());
            bool needRedisp = false;
            ConfigurePartAppearance(p, needRedisp, isGhost);
            if (needRedisp) {
                if (recomputeGeometry && !showedWait && g_app.parts.size() > 24) {
                    SetStatusBadge(true, L"正在更新模型外觀...", true);
                    prevCur = SetCursor(LoadCursor(nullptr, IDC_WAIT));
                    showedWait = true;
                }
                g_app.context->Redisplay(p.aisShape, Standard_False);
            } else {
                p.aisShape->SynchronizeAspects();
            }
        }
        if (showedWait) {
            SetCursor(prevCur);
        }

        if (updateComposite && !g_app.view.IsNull()) {
            g_app.view->Redraw();
            UpdateCompositeView();
        }
    });
}

// PTC Creo Parametric Standard Coordinate System: +Y Up, +Z Front, +X Right
static void ApplyCreoCameraOrientation(CreoView v) {
    if (g_app.view.IsNull()) return;
    const Handle(Graphic3d_Camera)& cam = g_app.view->Camera();
    if (cam.IsNull()) return;

    gp_Pnt center = g_app.modelCenter;
    double dist = cam->Distance();
    if (dist < 1.0) dist = 500.0;

    gp_Dir dir(0.0, 0.0, 1.0);
    gp_Dir up(0.0, 1.0, 0.0);

    switch (v) {
        case CreoView::Iso:
            // Creo Standard Orientation (front-right 3/4 view, +Y up)
            dir = gp_Dir(0.65, 0.45, 0.85);
            up  = gp_Dir(0.0, 1.0, 0.0);
            break;
        case CreoView::Front:
            // Creo FRONT: viewer at +Z looking toward -Z, +Y up, +X right
            dir = gp_Dir(0.0, 0.0, 1.0);
            up  = gp_Dir(0.0, 1.0, 0.0);
            break;
        case CreoView::Back:
            // Creo BACK: viewer at -Z looking toward +Z, +Y up, -X right
            dir = gp_Dir(0.0, 0.0, -1.0);
            up  = gp_Dir(0.0, 1.0, 0.0);
            break;
        case CreoView::Right:
            // Creo RIGHT: viewer at +X looking toward -X, +Y up, -Z right
            dir = gp_Dir(1.0, 0.0, 0.0);
            up  = gp_Dir(0.0, 1.0, 0.0);
            break;
        case CreoView::Left:
            // Creo LEFT: viewer at -X looking toward +X, +Y up, +Z right
            dir = gp_Dir(-1.0, 0.0, 0.0);
            up  = gp_Dir(0.0, 1.0, 0.0);
            break;
        case CreoView::Top:
            // Creo TOP: viewer at +Y looking toward -Y, -Z up, +X right
            dir = gp_Dir(0.0, 1.0, 0.0);
            up  = gp_Dir(0.0, 0.0, -1.0);
            break;
    }

    gp_Pnt eye = center.Translated(gp_Vec(dir) * dist);
    cam->SetEyeAndCenter(eye, center);
    cam->SetUp(up);
    cam->OrthogonalizeUp();
}

static void InitPerPartAisObjects(bool resetCamera, bool fitCamera) {
    if (g_app.context.IsNull() || g_app.view.IsNull()) return;

    HideCompositeOverlay();
    g_app.context->RemoveAll(Standard_False);
    g_app.aisToPartIdx.clear();
    g_app.highlightShape.Nullify();

    if (g_app.parts.empty()) {
        g_app.cachedBeautyRGB.clear();
        g_app.cachedObjMask.clear();
        g_app.view->Redraw();
        return;
    }

    g_app.view->SetShadingModel(
        g_app.enableShading ? Graphic3d_TypeOfShadingModel_Phong : Graphic3d_TypeOfShadingModel_Unlit);
    g_app.view->SetComputedMode(Standard_False);
    g_app.view->Camera()->SetProjectionType(
        g_app.usePerspective
            ? Graphic3d_Camera::Projection_Perspective
            : Graphic3d_Camera::Projection_Orthographic);

    g_app.aisToPartIdx.reserve(g_app.parts.size() * 2);
    for (int i = 0; i < static_cast<int>(g_app.parts.size()); ++i) {
        auto& p = g_app.parts[static_cast<size_t>(i)];
        p.aisShape.Nullify();
        p.displayed = false;
        p.hadCustomAspects = false;
        p.hadFaceBoundaryDraw = true;
        p.appliedLineW = 1.0f;
        p.appearanceDirty = true;
        if (p.shape.IsNull()) continue;

        p.aisShape = new AIS_ColoredShape(p.shape);
        p.aisShape->Attributes()->SetAutoTriangulation(Standard_False);
        bool dummyNeed = false;
        ConfigurePartAppearance(p, dummyNeed);
        g_app.aisToPartIdx[p.aisShape.get()] = i;

        if (p.visible) {
            g_app.context->Display(p.aisShape, AIS_Shaded, 0, Standard_False);
            p.displayed = true;
        }
    }

    if (resetCamera) {
        ApplyCreoCameraOrientation(CreoView::Iso);
    }
    if (resetCamera || fitCamera) {
        g_app.view->FitAll(0.08, Standard_False);
    }
    g_app.view->ZFitAll(2.0);
    g_app.view->Redraw();
    UpdateCompositeView();
}

static int CountVisibleParts() {
    int vis = 0;
    for (const auto& p : g_app.parts) {
        if (p.visible) ++vis;
    }
    return vis;
}

static void PushHistorySnapshot(const std::wstring& label);
static bool IsMeasureTargetPart(int partIdx);
static void ActivateMeasureSelectionModes();
static void RebuildMeasureBBoxVisual();

// O(K_changed) instant visibility toggle: zero BRepBndLib, zero compound rebuild, zero VBO re-upload!
static void SyncPartsVisibilityFast(
    bool refitCamera,
    bool debounceLineArt = false,
    const std::wstring& histLabel = L"")
{
    if (g_app.context.IsNull() || g_app.view.IsNull()) return;

    std::wstring err;
    bool ok = SafeInvoke([&]() {
        if (g_app.hwndViewGL) {
            KillTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE);
        }

        const int totalParts = static_cast<int>(g_app.parts.size());
        int visCount = 0;

        for (int i = 0; i < totalParts; ++i) {
            auto& p = g_app.parts[static_cast<size_t>(i)];
            if (p.visible) ++visCount;
            if (p.aisShape.IsNull()) continue;

            if (p.visible && !p.displayed) {
                const bool isGhost = g_app.measureMode && !IsMeasureTargetPart(i);
                bool needRedisp = false;
                if (p.appearanceDirty || g_app.measureMode) {
                    ConfigurePartAppearance(p, needRedisp, isGhost);
                }
                g_app.context->Display(p.aisShape, AIS_Shaded, g_app.measureMode ? -1 : 0, Standard_False);
                p.displayed = true;
                if (needRedisp) {
                    g_app.context->Redisplay(p.aisShape, Standard_False);
                }
            } else if (!p.visible && p.displayed) {
                g_app.context->Erase(p.aisShape, Standard_False);
                p.displayed = false;
            }
        }

        if (g_app.measureMode) {
            ActivateMeasureSelectionModes();
            if (g_app.measureWholeAsm && g_app.measureShowBBox) {
                RebuildMeasureBBoxVisual();
            }
        }

        if (refitCamera && visCount > 0) {
            g_app.view->FitAll(0.08, Standard_False);
            g_app.view->ZFitAll(2.0);
            if (!g_app.view->Camera().IsNull()) {
                g_app.modelCenter = g_app.view->Camera()->Center();
                g_app.rotPivot = g_app.modelCenter;
            }
        }

        if (!g_app.lineArtMode) {
            // Pure STEP Viewer mode: 0ms instant hardware OpenGL update!
            HideCompositeOverlay();
            SyncLiveSelectionHighlight(false);
            g_app.view->Redraw();
        } else if (visCount == 0) {
            HideCompositeOverlay();
            g_app.cachedBeautyRGB.clear();
            g_app.cachedObjMask.clear();
            g_app.view->Redraw();
        } else if (debounceLineArt) {
            // Immediate live OpenGL feedback while rapidly clicking checkboxes; crisp 2x outline 70ms later
            HideCompositeOverlay();
            g_app.view->Redraw();
            ScheduleRecomposite(70);
        } else {
            HideCompositeOverlay();
            g_app.view->Redraw();
            UpdateCompositeView();
        }

        if (visCount == 0 && totalParts > 0) {
            SetStatusBadge(false, L"已隱藏所有零件（可點擊「全部顯示」）", true);
        } else if (totalParts > 0) {
            std::wostringstream oss;
            oss << L"已更新顯示｜" << visCount << L" / " << totalParts << L" 個零件";
            SetStatusBadge(false, oss.str(), true);
        }

        RepaintTopBarNow();
        RepaintPartsPanelNow();
    }, &err);

    if (!ok) {
        SetStatusBadge(false, L"更新零件顯示發生例外（已安全保護）", true);
    } else if (!histLabel.empty()) {
        PushHistorySnapshot(histLabel);
    }
}

static int CountTransparentPartsIn(const std::vector<int>& partIds) {
    int cnt = 0;
    const int n = static_cast<int>(g_app.parts.size());
    for (int idx : partIds) {
        if (idx >= 0 && idx < n && g_app.parts[static_cast<size_t>(idx)].userTransparent) {
            ++cnt;
        }
    }
    return cnt;
}

static void TogglePartsTransparency(const std::vector<int>& partIds) {
    if (partIds.empty() || g_app.parts.empty()) return;
    const int n = static_cast<int>(g_app.parts.size());
    // If all selected are already transparent -> restore opaque; otherwise make all transparent
    const int curTransN = CountTransparentPartsIn(partIds);
    const bool targetTrans = (curTransN < static_cast<int>(partIds.size()));
    bool anyChanged = false;
    for (int idx : partIds) {
        if (idx >= 0 && idx < n) {
            auto& p = g_app.parts[static_cast<size_t>(idx)];
            if (p.userTransparent != targetTrans) {
                p.userTransparent = targetTrans;
                p.appearanceDirty = true;
                anyChanged = true;
            }
            if (targetTrans && !p.visible) {
                p.visible = true;
                anyChanged = true;
            }
        }
    }
    if (!anyChanged) return;
    SyncPartsVisibilityFast(false, false);
    ApplyShapeAppearance(false, !g_app.measureMode);
    if (g_app.measureMode && !g_app.view.IsNull()) {
        g_app.view->Redraw();
    }
    SetStatusBadge(false, targetTrans ? L"已將選取零件設為半透明" : L"已恢復選取零件為不透明", true);
    RepaintPartsPanelNow();
    if (!g_app.measureMode) {
        PushHistorySnapshot(targetTrans ? L"零件設為半透明" : L"零件恢復不透明");
    }
}

// -----------------------------------------------------------------------------
// Edits-Only Undo / Redo Timeline Engine (Ctrl+Z / Ctrl+Y / Ctrl+Shift+Z)
// Tracks real parameter, visibility & transparency edits ONLY (never camera or selection!)
// -----------------------------------------------------------------------------

static bool CanUndo() {
    return g_app.historyIdx > 0 && g_app.historyIdx < static_cast<int>(g_app.history.size());
}

static bool CanRedo() {
    return g_app.historyIdx >= 0 && (g_app.historyIdx + 1) < static_cast<int>(g_app.history.size());
}

static AppSnapshot CaptureCurrentSnapshot(const std::wstring& label) {
    AppSnapshot s;
    s.partVis.reserve(g_app.parts.size());
    s.partTrans.reserve(g_app.parts.size());
    for (const auto& p : g_app.parts) {
        s.partVis.push_back(p.visible ? 1 : 0);
        s.partTrans.push_back(p.userTransparent ? 1 : 0);
    }
    s.lineArtMode = g_app.lineArtMode;
    s.outerWidth = g_app.outerWidth;
    s.innerWidth = g_app.innerWidth;
    s.outerStyle = g_app.outerStyle;
    s.showStepColors = g_app.showStepColors;
    s.enableShading = g_app.enableShading;
    s.bgPreset = g_app.bgPreset;
    s.label = label;
    return s;
}

static bool SnapshotsEqual(const AppSnapshot& a, const AppSnapshot& b) {
    if (a.partVis != b.partVis) return false;
    if (a.partTrans != b.partTrans) return false;
    if (a.lineArtMode != b.lineArtMode) return false;
    if (std::fabs(a.outerWidth - b.outerWidth) > 0.01f) return false;
    if (std::fabs(a.innerWidth - b.innerWidth) > 0.01f) return false;
    if (a.outerStyle != b.outerStyle) return false;
    if (a.showStepColors != b.showStepColors) return false;
    if (a.enableShading != b.enableShading) return false;
    if (a.bgPreset != b.bgPreset) return false;
    return true;
}

static void ResetHistory(const std::wstring& label = L"初始狀態") {
    g_app.history.clear();
    g_app.history.push_back(CaptureCurrentSnapshot(label));
    g_app.historyIdx = 0;
    RepaintTopBarNow();
}

static void PushHistorySnapshot(const std::wstring& label) {
    if (g_app.restoringHistory || g_app.isLoading.load()) return;
    AppSnapshot cur = CaptureCurrentSnapshot(label);
    if (g_app.historyIdx >= 0 && g_app.historyIdx < static_cast<int>(g_app.history.size())) {
        if (SnapshotsEqual(g_app.history[static_cast<size_t>(g_app.historyIdx)], cur)) {
            return;
        }
        g_app.history.resize(static_cast<size_t>(g_app.historyIdx + 1));
    } else {
        g_app.history.clear();
    }
    g_app.history.push_back(std::move(cur));
    constexpr size_t kMaxHistory = 50;
    if (g_app.history.size() > kMaxHistory) {
        g_app.history.erase(g_app.history.begin());
    }
    g_app.historyIdx = static_cast<int>(g_app.history.size()) - 1;
    RepaintTopBarNow();
}

static void RestoreHistorySnapshot(const AppSnapshot& target, const std::wstring& statusMsg) {
    if (g_app.isLoading.load()) return;
    g_app.restoringHistory = true;
    if (g_app.hwndViewGL) KillTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE);

    SafeInvoke([&]() {
        bool visChanged = false;
        bool transChanged = false;
        if (target.partVis.size() == g_app.parts.size()) {
            for (size_t i = 0; i < g_app.parts.size(); ++i) {
                bool nv = (target.partVis[i] != 0);
                if (g_app.parts[i].visible != nv) {
                    g_app.parts[i].visible = nv;
                    visChanged = true;
                }
            }
        }
        if (target.partTrans.size() == g_app.parts.size()) {
            for (size_t i = 0; i < g_app.parts.size(); ++i) {
                bool nt = (target.partTrans[i] != 0);
                if (g_app.parts[i].userTransparent != nt) {
                    g_app.parts[i].userTransparent = nt;
                    g_app.parts[i].appearanceDirty = true;
                    transChanged = true;
                }
            }
        }

        const bool modeChanged = (g_app.lineArtMode != target.lineArtMode);
        const bool bgChanged = (g_app.bgPreset != target.bgPreset);
        const bool appChanged =
            transChanged ||
            (g_app.showStepColors != target.showStepColors) ||
            (g_app.enableShading != target.enableShading) ||
            (std::fabs(g_app.innerWidth - target.innerWidth) > 0.01f) ||
            modeChanged;

        g_app.lineArtMode = target.lineArtMode;
        g_app.outerWidth = target.outerWidth;
        g_app.innerWidth = target.innerWidth;
        g_app.outerStyle = target.outerStyle;
        g_app.showStepColors = target.showStepColors;
        g_app.enableShading = target.enableShading;
        g_app.bgPreset = target.bgPreset;

        if (bgChanged) {
            ApplyViewportBackground(false);
            if (g_app.hwndBgBar) InvalidateRect(g_app.hwndBgBar, nullptr, FALSE);
        }

        // Camera angle & selection stay completely untouched on Undo/Redo!
        if (visChanged && appChanged) {
            SyncPartsVisibilityFast(false, false);
            ApplyShapeAppearance(false, true);
        } else if (visChanged) {
            SyncPartsVisibilityFast(false, false);
        } else if (appChanged) {
            ApplyShapeAppearance(false, true);
        } else if (bgChanged && g_app.lineArtMode && (g_app.cachedBeautyHasActualBg || HasVisibleTranslucentPart())) {
            UpdateCompositeView();
        } else {
            RecompositeFromCache();
        }

        SetStatusBadge(false, statusMsg, true);
        RepaintPanelNow();
        RepaintTopBarNow();
        RepaintPartsPanelNow();
    });

    g_app.restoringHistory = false;
}

static void HideQuickBar();
static void ExitMeasureMode(bool restoreScene = true);

static void UndoHistory() {
    if (g_app.isLoading.load()) return;
    HideQuickBar();
    if (g_app.measureMode) {
        ExitMeasureMode(true);
    }
    if (!CanUndo()) {
        SetStatusBadge(false, L"已經是最初步驟", true);
        return;
    }
    std::wstring undoneLbl = g_app.history[static_cast<size_t>(g_app.historyIdx)].label;
    --g_app.historyIdx;
    RestoreHistorySnapshot(
        g_app.history[static_cast<size_t>(g_app.historyIdx)],
        undoneLbl.empty() ? L"已返回上一步" : (L"已返回上一步｜" + undoneLbl));
}

static void RedoHistory() {
    if (g_app.isLoading.load()) return;
    HideQuickBar();
    if (g_app.measureMode) {
        ExitMeasureMode(true);
    }
    if (!CanRedo()) {
        SetStatusBadge(false, L"已經是最新步驟", true);
        return;
    }
    ++g_app.historyIdx;
    std::wstring redoneLbl = g_app.history[static_cast<size_t>(g_app.historyIdx)].label;
    RestoreHistorySnapshot(
        g_app.history[static_cast<size_t>(g_app.historyIdx)],
        redoneLbl.empty() ? L"已回到下一步" : (L"已回到下一步｜" + redoneLbl));
}

static void SetLineArtMode(bool enableLineArt, bool recordHistory = true) {
    HideQuickBar();
    if (g_app.measureMode) {
        g_app.measureSavedLineArtMode = enableLineArt;
        ExitMeasureMode(true);
        if (recordHistory) {
            PushHistorySnapshot(enableLineArt ? L"切換線稿模式" : L"切換純瀏覽模式");
        }
        return;
    }
    if (g_app.lineArtMode == enableLineArt) return;
    g_app.lineArtMode = enableLineArt;
    RepaintPanelNow();
    RepaintTopBarNow();
    ApplyShapeAppearance(true, true);
    SetStatusBadge(false,
                   enableLineArt ? L"已切換｜線稿模式（外框與粗細）" : L"已切換｜純瀏覽模式（極速 3D 檢視）",
                   true);
    if (recordHistory) {
        PushHistorySnapshot(enableLineArt ? L"切換線稿模式" : L"切換純瀏覽模式");
    }
}

static void SetViewportBgPreset(ViewportBgPreset preset, bool recordHistory = true) {
    if (g_app.bgPreset == preset) return;
    g_app.bgPreset = preset;
    const ViewportBgSpec& sp = GetViewportBgSpec(preset);
    ApplyViewportBackground(!g_app.lineArtMode);
    if (g_app.hwndBgBar) {
        InvalidateRect(g_app.hwndBgBar, nullptr, FALSE);
        UpdateWindow(g_app.hwndBgBar);
    }
    if (g_app.hwndMeasureCard && IsWindowVisible(g_app.hwndMeasureCard)) {
        InvalidateRect(g_app.hwndMeasureCard, nullptr, FALSE);
        UpdateWindow(g_app.hwndMeasureCard);
    }
    if (g_app.lineArtMode) {
        if (g_app.cachedBeautyHasActualBg || HasVisibleTranslucentPart()) {
            UpdateCompositeView();
            SetStatusBadge(false, std::wstring(L"背景｜") + sp.label, true);
        } else {
            RecompositeFromCache(std::wstring(L"背景｜") + sp.label);
        }
    } else {
        SetStatusBadge(false, std::wstring(L"背景｜") + sp.label, true);
    }
    if (recordHistory) {
        PushHistorySnapshot(std::wstring(L"切換背景：") + sp.label);
    }
}

// -----------------------------------------------------------------------------
// Creo-Style 3D Measurement Engine (Vertex / Edge / Face + Max Envelope LxWxH)
// -----------------------------------------------------------------------------

static void LayoutMainChildWindows();
static void HideQuickBar();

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

static bool CopyTextToClipboard(HWND owner, const std::wstring& txt) {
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

static std::wstring FormatMm(double v, int prec = 2) {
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

static void ClearMeasureHoverVisual(bool redraw = false) {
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

static void RebuildMeasureBBoxVisual() {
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

static void ClearMeasureEntities(bool redraw = true) {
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

static bool IsMeasureTargetPart(int partIdx) {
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

static void ActivateMeasureSelectionModes() {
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

static void HandleMeasureViewportHover(int x, int y) {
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

static void HandleMeasureViewportClick(int x, int y) {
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

static void SetMeasureTool(MeasureTool tool) {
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

static void ToggleMeasureBBox() {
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

static void ExitMeasureMode(bool restoreScene) {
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

static void EnterMeasureMode(const std::vector<int>& partIds, bool wholeAsm = false) {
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

static std::wstring ToLowerWStr(std::wstring s) {
    for (wchar_t& ch : s) {
        ch = static_cast<wchar_t>(towlower(ch));
    }
    return s;
}

static void RebuildVisibleTreeRows() {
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

static void DisplayShape(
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

static TopoDS_Shape BuildDefaultDemoShape(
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

static void LoadStepAsync(std::wstring wpath) {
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

static void OpenStepDialog() {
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
        if (!idlv::ExtractVectorSceneHLR(task->visibleShapes, task->camSnap, task->preferPolyAlgo, scene, hlrErr)) {
            done->ok = false;
            done->errorMsg = hlrErr;
            return;
        }
        std::wstring saveErr;
        if (!idlv::SaveVectorToFile(task->filePath, task->fmt, scene, task->opts, saveErr)) {
            done->ok = false;
            done->errorMsg = saveErr;
            return;
        }
        done->ok = true;
        done->segCount = scene.TotalSegments();
    }, &fatalErr);

    if (!safeOk && !done->ok) {
        done->errorMsg = L"向量線稿運算發生例外（已安全攔截）：\n" + fatalErr;
    }
    auto t1 = std::chrono::steady_clock::now();
    done->elapsedSec = std::chrono::duration<double>(t1 - t0).count();

    delete task;
    g_app.isExportingVector = false;
    if (g_app.isClosing.load() ||
        !PostMessageW(g_app.hwndMain, WM_VECTOR_EXPORT_DONE, reinterpret_cast<WPARAM>(done), 0)) {
        delete done;
    }
    return 0;
}

static void StartVectorExportDialog(idlv::VectorExportFormat fmt) {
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

    auto* task = new VectorExportTask();
    task->filePath = filename;
    task->fmt = fmt;
    task->visibleShapes = std::move(visShapes);
    task->camSnap = idlv::CaptureCameraSnapshot(g_app.view->Camera());
    task->opts.outerWidthPx = g_app.lineArtMode ? std::max(0.5f, g_app.outerWidth) : 1.8f;
    task->opts.innerWidthPx = g_app.lineArtMode ? std::max(0.2f, g_app.innerWidth) : 0.8f;
    task->opts.transparentBg = (g_app.transparentExport || g_app.pureLineArtExport);
    const ViewportBgSpec& bgSp = GetViewportBgSpec(g_app.bgPreset);
    task->opts.bgR = bgSp.topR;
    task->opts.bgG = bgSp.topG;
    task->opts.bgB = bgSp.topB;
    task->preferPolyAlgo = g_app.isMeshOnlyModel;

    SetStatusBadge(true, std::wstring(L"正在運算真向量線稿 (") + fmtName + L")...", true);

    HANDLE hThread = CreateThread(nullptr, 16 * 1024 * 1024, VectorExportThreadProc, task, 0, nullptr);
    if (hThread) {
        CloseHandle(hThread);
    } else {
        delete task;
        g_app.isExportingVector = false;
        SetStatusBadge(false, L"無法建立向量匯出執行緒", true);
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

    // Always export at 2x high resolution (clamped safely to 4096px max dimension)
    float scale = 2.0f;
    if (baseW * scale > 4096.0f) scale = 4096.0f / static_cast<float>(baseW);
    if (baseH * scale > 4096.0f) scale = std::min(scale, 4096.0f / static_cast<float>(baseH));
    scale = std::max(1.0f, scale);

    int expW = static_cast<int>(std::lround(baseW * scale));
    int expH = static_cast<int>(std::lround(baseH * scale));

    SetStatusBadge(true, L"正在算圖並匯出高解析 PNG...", true);
    HCURSOR prevCur = SetCursor(LoadCursor(nullptr, IDC_WAIT));

    const bool doPureLineArt = g_app.pureLineArtExport;
    const bool needTempPureWhite = doPureLineArt && (g_app.showStepColors || g_app.enableShading);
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
            ApplyShapeAppearance(true, false);
        }

        okCap = CaptureBeautyAndDepthNormal(
            expW, expH, scale, expBeauty, expInnerInk, expObjMask, expDepth, expNormZ, expHasDepth,
            keepRealBg, (anyTrans && wantTransBg && !doPureLineArt) ? &expTransAlpha : nullptr);

        if (needTempPureWhite) {
            g_app.showStepColors = savedStepColors;
            g_app.enableShading = savedShading;
            ApplyShapeAppearance(true, false);
        }

        if (!okCap) return;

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

        okSave = SaveBGRAtoPNG(filename, expW, expH, expBGRA.data());
    }, &expErr);

    // Ensure original display flags are always restored even if an exception occurred
    if (needTempPureWhite &&
        (g_app.showStepColors != savedStepColors || g_app.enableShading != savedShading)) {
        g_app.showStepColors = savedStepColors;
        g_app.enableShading = savedShading;
        ApplyShapeAppearance(true, false);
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

static void CopyCurrentViewToClipboard(CopyMode mode = CopyMode::Current) {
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
    const bool needTempPureWhite = doPureLineArt && (g_app.showStepColors || g_app.enableShading);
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

    if (needTempPureWhite &&
        (g_app.showStepColors != savedStepColors || g_app.enableShading != savedShading)) {
        g_app.showStepColors = savedStepColors;
        g_app.enableShading = savedShading;
        ApplyShapeAppearance(true, false);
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
    g_app.view->ZFitAll(2.0);
    g_app.view->Redraw();
    UpdateCompositeView();
}

static void SetCreoView(CreoView orient) {
    if (g_app.view.IsNull()) return;
    HideCompositeOverlay();
    ApplyCreoCameraOrientation(orient);
    g_app.view->FitAll(0.08, Standard_False);
    g_app.view->ZFitAll(2.0);
    g_app.view->Redraw();
    UpdateCompositeView();
}

static void HandleViewMouseWheel(WPARAM wParam, int clientX, int clientY) {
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

static void StartNavInteraction(NavMode mode, int x, int y) {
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
        g_app.view->ZFitAll(2.0);
    }
    UpdateCompositeView();
}

// -----------------------------------------------------------------------------
// Custom GDI+ Warm Orange + Cream Rounded Sidebar UI + Flat 2D Walking Cat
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

// Option 4: Ultra-minimalist flat 2D 8-bit Mochi Loaf walking cat (pure white + crisp charcoal outline, zero shading/mouth)
static void DrawFlatWalkingCat(Gdiplus::Graphics& g, float cx, float footY, uint32_t tick) {
    static constexpr int kW = 17;
    static constexpr int kH = 12;
    static const char* const kFrames[3][kH] = {
        { // Frame 0: stride open, gentle bounce up
            "..........#...#..",
            ".##......#W###W#.",
            "#W#.....#WWWWWWW#",
            "#W#.####WWWW#W#W#",
            ".#W#WWWWWWWWWWWW#",
            "..#WWWWWWWWWWWWW#",
            "..#WWWWWWWWWWWW#.",
            "..#WWWWWWWWWWW#..",
            "..#W##WWWW##W#...",
            ".#W#..#W#..#W#...",
            ".##...##....##...",
            ".................",
        },
        { // Frame 1: mid-trot, legs tucked, 1px bounce down
            ".................",
            "..##......#...#..",
            ".#W#.....#W###W#.",
            ".#W#.####WWWWWWW#",
            "..#W#WWWWWWW#W#W#",
            "..#WWWWWWWWWWWWW#",
            "..#WWWWWWWWWWWW#.",
            "..#WWWWWWWWWWW#..",
            "...#W######W#....",
            "...#W#....#W#....",
            "...##......##....",
            ".................",
        },
        { // Frame 2: forward push-off stride, tail upbeat
            "..........#...#..",
            "..##.....#W###W#.",
            ".#W#....#WWWWWWW#",
            ".#W#####WWWW#W#W#",
            "..#WWWWWWWWWWWWW#",
            "..#WWWWWWWWWWWWW#",
            "..#WWWWWWWWWWWW#.",
            "..#WWWWWWWWWWW#..",
            "..#W##WWWWW##W#..",
            "..#W#.#W#....#W#.",
            "..##..##......##.",
            ".................",
        }
    };

    // Smooth 4-step trot cycle: 0 -> 1 -> 2 -> 1 (advances every ~170ms)
    static constexpr int kCycle[4] = {0, 1, 2, 1};
    const int frameIdx = kCycle[(tick / 2) % 4];
    const char* const* grid = kFrames[frameIdx];

    // Integer-snapped pixel scale for razor-sharp retro pixel art at any DPI (2px at 100%, 3px at 150%)
    const float px = std::max(2.0f, std::round(Sf(2.0f)));
    const float originX = std::floor(cx - (static_cast<float>(kW) * px) * 0.5f);
    const float originY = std::floor(footY - (static_cast<float>(kH - 1) * px));

    const Gdiplus::SmoothingMode prevSmooth = g.GetSmoothingMode();
    const Gdiplus::PixelOffsetMode prevOffset = g.GetPixelOffsetMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

    Gdiplus::SolidBrush whiteBr(kColWhite);
    Gdiplus::SolidBrush darkBr(kColDark);

    for (int row = 0; row < kH; ++row) {
        const char* line = grid[row];
        const float py = originY + static_cast<float>(row) * px;
        for (int col = 0; col < kW; ++col) {
            const char c = line[col];
            if (c == '.') continue;
            const float rx = originX + static_cast<float>(col) * px;
            g.FillRectangle(c == '#' ? &darkBr : &whiteBr, rx, py, px, px);
        }
    }

    g.SetPixelOffsetMode(prevOffset);
    g.SetSmoothingMode(prevSmooth);
}

static void ComputePanelLayout(int w, int h) {
    auto& L = g_app.layout;
    const float pad = Sf(14.0f);
    const float cw = static_cast<float>(w) - pad * 2.0f;

    // First compute natural content height to clamp scroll smoothly
    const float statusH = g_app.isLoading.load() ? Sf(62.0f) : Sf(28.0f);
    const float contentTop = Sf(10.0f);
    const float modeCardsH = Sf(64.0f);
    const float weightsCardBlockH = g_app.lineArtMode ? (Sf(156.0f) + Sf(8.0f)) : 0.0f;
    const float fixedBlocksH =
        Sf(30.0f) + statusH + Sf(8.0f) +    // Brand header + status/progress
        Sf(42.0f) +                         // Open 3D model button
        modeCardsH + Sf(8.0f) +             // Big equal-weight Mode Switcher (Line-Art | Pure Viewer)
        weightsCardBlockH +                 // Card 01 (shown only in Line-Art mode)
        Sf(76.0f) + Sf(8.0f) +              // Card 02 (Color + Soft Shading)
        Sf(152.0f) + Sf(8.0f) +             // Card 03 (High-Res PNG + True Vector Export)
        Sf(102.0f) + Sf(12.0f);             // Min Footer (info + file assoc button) + bottom padding
    const float totalNaturalH = contentTop + fixedBlocksH;
    g_app.panelMaxScroll = std::max(0.0f, totalNaturalH - static_cast<float>(h));
    g_app.panelScrollY = std::clamp(g_app.panelScrollY, 0.0f, g_app.panelMaxScroll);

    float y = contentTop - g_app.panelScrollY;

    // Brand header + Status/Progress pill (expands cleanly to 62px when loading so cat never touches text!)
    y += Sf(30.0f);
    L.statusPill = {pad, y, cw, statusH};
    y += statusH + Sf(8.0f);

    // Primary Open 3D Model Button
    L.btnOpen = {pad, y, cw, Sf(35.0f)};
    y += Sf(42.0f);

    // Equal-importance 2-Mode Big Icon Switcher: Line-Art Mode vs Pure STEP Viewer Mode
    const float modeGap = Sf(8.0f);
    const float modeW = (cw - modeGap) * 0.5f;
    L.btnModeLineArt    = {pad, y, modeW, modeCardsH};
    L.btnModePureViewer = {pad + modeW + modeGap, y, modeW, modeCardsH};
    y += modeCardsH + Sf(8.0f);

    // Card 01: Line Weights + 4-Mode Perspective Style Selector + Clickable px Badges (Line-Art mode only!)
    const float cPad = Sf(11.0f);
    const float innerW = cw - cPad * 2.0f;
    const float badgeW = Sf(60.0f);
    if (g_app.lineArtMode) {
        L.cardWeights      = {pad, y, cw, Sf(156.0f)};
        L.outerValueBadge  = {pad + cPad + innerW - badgeW, y + Sf(27.0f), badgeW, Sf(19.0f)};
        L.sliderOuterHit   = {pad + cPad, y + Sf(45.0f), innerW, Sf(22.0f)};
        L.sliderOuterTrack = {pad + cPad + Sf(7.0f), y + Sf(53.0f), innerW - Sf(14.0f), Sf(6.0f)};

        const float sGap = Sf(4.0f);
        const float sw = (innerW - sGap * 3.0f) / 4.0f;
        const float sy = y + Sf(72.0f);
        L.btnStyleHybrid  = {pad + cPad + (sw + sGap) * 0.0f, sy, sw, Sf(23.0f)};
        L.btnStyleDepth   = {pad + cPad + (sw + sGap) * 1.0f, sy, sw, Sf(23.0f)};
        L.btnStyleLight   = {pad + cPad + (sw + sGap) * 2.0f, sy, sw, Sf(23.0f)};
        L.btnStyleUniform = {pad + cPad + (sw + sGap) * 3.0f, sy, sw, Sf(23.0f)};

        L.innerValueBadge  = {pad + cPad + innerW - badgeW, y + Sf(105.0f), badgeW, Sf(19.0f)};
        L.sliderInnerHit   = {pad + cPad, y + Sf(124.0f), innerW, Sf(22.0f)};
        L.sliderInnerTrack = {pad + cPad + Sf(7.0f), y + Sf(132.0f), innerW - Sf(14.0f), Sf(6.0f)};
        y += L.cardWeights.h + Sf(8.0f);
    } else {
        L.cardWeights      = {};
        L.outerValueBadge  = {};
        L.sliderOuterHit   = {};
        L.sliderOuterTrack = {};
        L.btnStyleHybrid   = {};
        L.btnStyleDepth    = {};
        L.btnStyleLight    = {};
        L.btnStyleUniform  = {};
        L.innerValueBadge  = {};
        L.sliderInnerHit   = {};
        L.sliderInnerTrack = {};
    }

    // Card 02: Appearance & Display (Color + Soft Shading)
    L.cardDisplay = {pad, y, cw, Sf(76.0f)};
    L.toggleStepColor = {pad + cPad, y + Sf(26.0f), innerW, Sf(22.0f)};
    L.toggleShading   = {pad + cPad, y + Sf(50.0f), innerW, Sf(22.0f)};
    y += L.cardDisplay.h + Sf(8.0f);

    // Card 03: High-Res PNG + True Vector Export (SVG / PDF / DXF)
    L.cardExport = {pad, y, cw, Sf(152.0f)};
    L.toggleTransparent = {pad + cPad, y + Sf(26.0f), innerW, Sf(22.0f)};
    L.togglePureLineArt = {pad + cPad, y + Sf(50.0f), innerW, Sf(22.0f)};
    L.btnExport         = {pad + cPad, y + Sf(75.0f), innerW, Sf(32.0f)};
    L.btnExportVector   = {pad + cPad, y + Sf(113.0f), innerW, Sf(30.0f)};
    y += L.cardExport.h + Sf(8.0f);

    // Footer Info Card + One-Click Double-Click File Association Button
    float remH = std::max(Sf(102.0f), static_cast<float>(h) - (y + g_app.panelScrollY) - Sf(10.0f));
    L.cardInfo = {pad, y, cw, remH};
    L.btnFileAssoc = {pad + Sf(9.0f), L.cardInfo.y + L.cardInfo.h - Sf(32.0f), cw - Sf(18.0f), Sf(24.0f)};
}

static UiItemId HitTestPanel(float x, float y) {
    const auto& L = g_app.layout;
    if (L.btnOpen.Contains(x, y)) return UiItemId::BtnOpen;
    if (L.btnModeLineArt.Contains(x, y)) return UiItemId::ModeLineArt;
    if (L.btnModePureViewer.Contains(x, y)) return UiItemId::ModePureViewer;
    if (g_app.lineArtMode) {
        if (L.outerValueBadge.Contains(x, y)) return UiItemId::EditOuterPx;
        if (L.sliderOuterHit.Contains(x, y)) return UiItemId::SliderOuter;
        if (L.btnStyleHybrid.Contains(x, y)) return UiItemId::StyleHybrid;
        if (L.btnStyleDepth.Contains(x, y)) return UiItemId::StyleDepth;
        if (L.btnStyleLight.Contains(x, y)) return UiItemId::StyleLight;
        if (L.btnStyleUniform.Contains(x, y)) return UiItemId::StyleUniform;
        if (L.innerValueBadge.Contains(x, y)) return UiItemId::EditInnerPx;
        if (L.sliderInnerHit.Contains(x, y)) return UiItemId::SliderInner;
    }
    if (L.toggleStepColor.Contains(x, y)) return UiItemId::ToggleStepColor;
    if (L.toggleShading.Contains(x, y)) return UiItemId::ToggleShading;
    if (L.toggleTransparent.Contains(x, y)) return UiItemId::ToggleTransparent;
    if (L.togglePureLineArt.Contains(x, y)) return UiItemId::TogglePureLineArt;
    if (L.btnExport.Contains(x, y)) return UiItemId::BtnExport;
    if (L.btnExportVector.Contains(x, y)) return UiItemId::BtnExportVector;
    if (L.btnFileAssoc.Contains(x, y)) return UiItemId::BtnFileAssoc;
    return UiItemId::None;
}

static void DrawModeCardButton(
    Gdiplus::Graphics& g,
    const UiRect& rc,
    bool isLineArtCard,
    bool active,
    bool hovered,
    const std::wstring& title,
    const std::wstring& subtitle,
    const Gdiplus::Font& fTitle,
    const Gdiplus::Font& fSub)
{
    const float rad = Sf(13.0f);
    const Gdiplus::Color bg = active ? kColOrange : (hovered ? kColOrangeSoft : kColCardBg);
    const Gdiplus::Color bd = active ? kColOrange : (hovered ? kColOrange : kColCardBorder);
    const Gdiplus::Color iconCol = active ? kColWhite : (hovered ? kColOrangeText : kColDark);
    const Gdiplus::Color titleCol = active ? kColWhite : (hovered ? kColOrangeText : kColDark);
    const Gdiplus::Color subCol = active
                                      ? Gdiplus::Color(225, 255, 245, 236)
                                      : Gdiplus::Color(255, 118, 98, 82);

    FillRoundRect(g, rc, rad, bg);
    DrawRoundRectBorder(g, rc, rad, bd, active ? Sf(1.5f) : Sf(1.3f));

    // Crisp 24px-class vector icon centered at top of the card
    const float cx = rc.x + rc.w * 0.5f;
    const float cy = rc.y + Sf(19.0f);

    if (isLineArtCard) {
        // Isometric 3D cube with BOLD outer silhouette hexagon + THIN inner Y-edges
        const float rx = Sf(9.2f);
        const float ry = Sf(5.2f);
        const float hh = Sf(9.8f);
        Gdiplus::PointF hex[6] = {
            {cx,      cy - hh},
            {cx + rx, cy - ry},
            {cx + rx, cy + ry},
            {cx,      cy + hh},
            {cx - rx, cy + ry},
            {cx - rx, cy - ry}
        };
        // Thin inner edges first
        Gdiplus::Pen innerPen(active ? Gdiplus::Color(200, 255, 255, 255) : Gdiplus::Color(175, 78, 66, 55), Sf(1.15f));
        innerPen.SetStartCap(Gdiplus::LineCapRound);
        innerPen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&innerPen, cx, cy, cx, cy + hh);
        g.DrawLine(&innerPen, cx, cy, cx - rx, cy - ry);
        g.DrawLine(&innerPen, cx, cy, cx + rx, cy - ry);

        // Thick outer contour hexagon
        Gdiplus::Pen outerPen(iconCol, Sf(2.45f));
        outerPen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPolygon(&outerPen, hex, 6);
    } else {
        // Pure STEP Viewer icon: clean open 3D prism inside sleek smooth-view eye/orbit arcs
        const float rx = Sf(6.8f);
        const float ry = Sf(3.9f);
        const float hh = Sf(7.2f);
        Gdiplus::PointF hex[6] = {
            {cx,      cy - hh},
            {cx + rx, cy - ry},
            {cx + rx, cy + ry},
            {cx,      cy + hh},
            {cx - rx, cy + ry},
            {cx - rx, cy - ry}
        };
        Gdiplus::Pen cubePen(iconCol, Sf(1.55f));
        cubePen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPolygon(&cubePen, hex, 6);
        g.DrawLine(&cubePen, cx, cy, cx, cy + hh);
        g.DrawLine(&cubePen, cx, cy, cx - rx, cy - ry);
        g.DrawLine(&cubePen, cx, cy, cx + rx, cy - ry);

        // Sleek 360-degree fast-orbit side arcs around the cube
        Gdiplus::Pen arcPen(active ? Gdiplus::Color(220, 255, 255, 255) : kColOrange, Sf(1.65f));
        arcPen.SetStartCap(Gdiplus::LineCapRound);
        arcPen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawArc(&arcPen, cx - Sf(12.8f), cy - Sf(8.6f), Sf(25.6f), Sf(17.2f), 148.0f, 64.0f);
        g.DrawArc(&arcPen, cx - Sf(12.8f), cy - Sf(8.6f), Sf(25.6f), Sf(17.2f), -32.0f, 64.0f);
    }

    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::SolidBrush tBr(titleCol);
    g.DrawString(title.c_str(), -1, &fTitle,
                 Gdiplus::RectF(rc.x + Sf(4.0f), rc.y + Sf(32.5f), rc.w - Sf(8.0f), Sf(16.0f)),
                 &sf, &tBr);

    Gdiplus::SolidBrush sBr(subCol);
    g.DrawString(subtitle.c_str(), -1, &fSub,
                 Gdiplus::RectF(rc.x + Sf(4.0f), rc.y + Sf(47.5f), rc.w - Sf(8.0f), Sf(13.0f)),
                 &sf, &sBr);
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
        DrawRoundRectBorder(g, rc, radius, border, Sf(1.3f));
    }

    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush txtBr(textCol);

    Gdiplus::RectF tr(rc.x, rc.y, rc.w - (orangeAccentDot ? Sf(14.0f) : 0.0f), rc.h);
    g.DrawString(label.c_str(), -1, &font, tr, &sf, &txtBr);

    if (orangeAccentDot) {
        float dotD = Sf(8.0f);
        float dx = rc.x + rc.w - Sf(19.0f);
        float dy = rc.y + (rc.h - dotD) * 0.5f;
        Gdiplus::SolidBrush dotBr(kColOrange);
        g.FillEllipse(&dotBr, dx, dy, dotD, dotD);
    }
}

struct ThemedNoticeState {
    std::wstring headline;
    std::wstring body;
    bool isError = false;
    bool hoverOk = false;
    bool trackingMouse = false;
    bool done = false;
    UiRect okBtn;
};

static LRESULT CALLBACK ThemedNoticeWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ThemedNoticeState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            const int w = std::max(1, static_cast<int>(rc.right - rc.left));
            const int h = std::max(1, static_cast<int>(rc.bottom - rc.top));

            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
            HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

            {
                Gdiplus::Graphics g(memDC);
                g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
                g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
                g.Clear(kColSidebarBg);

                const float pad = Sf(14.0f);
                const float btnH = Sf(34.0f);
                const float btnW = Sf(104.0f);
                const float cardH = std::max(Sf(72.0f), static_cast<float>(h) - pad * 2.0f - btnH - Sf(12.0f));
                UiRect cardRc = {pad, pad, static_cast<float>(w) - pad * 2.0f, cardH};

                FillRoundRect(g, cardRc, Sf(15.0f), kColCardBg);
                DrawRoundRectBorder(g, cardRc, Sf(15.0f), kColCardBorder, Sf(1.2f));

                if (st) {
                    st->okBtn = {static_cast<float>(w) - pad - btnW,
                                 static_cast<float>(h) - pad - btnH,
                                 btnW, btnH};

                    // Cute pixel cat badge on left (exact same catSprite as app header!)
                    const float catBox = Sf(62.0f);
                    UiRect catBg = {cardRc.x + Sf(14.0f),
                                    cardRc.y + (cardRc.h - catBox) * 0.5f,
                                    catBox, catBox};
                    Gdiplus::Color badgeBg = st->isError ? Gdiplus::Color(255, 214, 72, 56) : kColOrange;
                    FillRoundRect(g, catBg, Sf(15.0f), badgeBg);
                    if (g_app.catSprite) {
                        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                        const float inset = Sf(6.0f);
                        g.DrawImage(g_app.catSprite,
                                    catBg.x + inset, catBg.y + inset,
                                    catBg.w - inset * 2.0f, catBg.h - inset * 2.0f);
                    }

                    // Small status checkmark / exclamation dot on bottom-right corner of cat badge
                    const float dotD = Sf(20.0f);
                    Gdiplus::RectF dotRc(catBg.x + catBg.w - dotD + Sf(4.0f),
                                         catBg.y + catBg.h - dotD + Sf(4.0f),
                                         dotD, dotD);
                    Gdiplus::SolidBrush ringBr(kColCardBg);
                    g.FillEllipse(&ringBr, dotRc.X - Sf(2.0f), dotRc.Y - Sf(2.0f),
                                  dotRc.Width + Sf(4.0f), dotRc.Height + Sf(4.0f));
                    Gdiplus::SolidBrush stBr(st->isError ? Gdiplus::Color(255, 196, 48, 36) : kColSuccess);
                    g.FillEllipse(&stBr, dotRc);
                    if (!st->isError) {
                        Gdiplus::Pen chkPen(kColWhite, Sf(2.2f));
                        chkPen.SetStartCap(Gdiplus::LineCapRound);
                        chkPen.SetEndCap(Gdiplus::LineCapRound);
                        chkPen.SetLineJoin(Gdiplus::LineJoinRound);
                        g.DrawLine(&chkPen, dotRc.X + Sf(5.2f), dotRc.Y + Sf(10.3f),
                                   dotRc.X + Sf(8.6f), dotRc.Y + Sf(13.6f));
                        g.DrawLine(&chkPen, dotRc.X + Sf(8.6f), dotRc.Y + Sf(13.6f),
                                   dotRc.X + Sf(14.8f), dotRc.Y + Sf(6.8f));
                    } else {
                        Gdiplus::Font fExcl(L"Microsoft JhengHei", 10.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
                        Gdiplus::StringFormat sfC;
                        sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
                        sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                        Gdiplus::SolidBrush wBr(kColWhite);
                        g.DrawString(L"!", -1, &fExcl, dotRc, &sfC, &wBr);
                    }

                    // Headline + Body text on right
                    const float textX = catBg.x + catBg.w + Sf(16.0f);
                    const float textW = std::max(Sf(100.0f), (cardRc.x + cardRc.w) - textX - Sf(14.0f));

                    Gdiplus::Font fHead(L"Microsoft JhengHei", 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
                    Gdiplus::Font fBody(L"Microsoft JhengHei", 9.6f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
                    Gdiplus::Font fBtn(L"Microsoft JhengHei", 10.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);

                    Gdiplus::StringFormat sfNear;
                    sfNear.SetAlignment(Gdiplus::StringAlignmentNear);
                    sfNear.SetLineAlignment(Gdiplus::StringAlignmentNear);
                    sfNear.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

                    Gdiplus::SolidBrush headBr(st->isError ? Gdiplus::Color(255, 196, 48, 36) : kColDark);
                    Gdiplus::SolidBrush bodyBr(kColInfoText);

                    Gdiplus::RectF headRc(textX, cardRc.y + Sf(14.0f), textW, Sf(24.0f));
                    g.DrawString(st->headline.c_str(), -1, &fHead, headRc, &sfNear, &headBr);

                    Gdiplus::RectF bodyRc(textX, cardRc.y + Sf(41.0f), textW, std::max(Sf(20.0f), cardRc.h - Sf(50.0f)));
                    g.DrawString(st->body.c_str(), -1, &fBody, bodyRc, &sfNear, &bodyBr);

                    // Signature orange pill OK button
                    Gdiplus::Color okBg = st->hoverOk ? kColOrangeHover : kColOrange;
                    DrawPillButton(g, st->okBtn, L"確定", fBtn, okBg, kColOrange, kColWhite, false);
                }
            }

            BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR: {
            if (st && LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, st->hoverOk ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            if (st) {
                if (!st->trackingMouse) {
                    TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                    TrackMouseEvent(&tme);
                    st->trackingMouse = true;
                }
                bool hov = st->okBtn.Contains(static_cast<float>(GET_X_LPARAM(lParam)),
                                              static_cast<float>(GET_Y_LPARAM(lParam)));
                if (hov != st->hoverOk) {
                    st->hoverOk = hov;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            if (st) {
                st->trackingMouse = false;
                if (st->hoverOk) {
                    st->hoverOk = false;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            if (st && st->okBtn.Contains(static_cast<float>(GET_X_LPARAM(lParam)),
                                         static_cast<float>(GET_Y_LPARAM(lParam)))) {
                st->done = true;
            }
            return 0;
        }
        case WM_KEYDOWN: {
            if (st && (wParam == VK_RETURN || wParam == VK_ESCAPE || wParam == VK_SPACE)) {
                st->done = true;
                return 0;
            }
            break;
        }
        case WM_CLOSE: {
            if (st) st->done = true;
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void ShowThemedNoticeDialog(
    HWND owner,
    const std::wstring& title,
    const std::wstring& headline,
    const std::wstring& body,
    bool isError)
{
    static bool sRegistered = false;
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    if (!sRegistered) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = ThemedNoticeWndProc;
        wc.hInstance = hInst;
        wc.hIcon = static_cast<HICON>(LoadImageW(
            hInst, MAKEINTRESOURCEW(101), IMAGE_ICON,
            GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
        wc.hIconSm = static_cast<HICON>(LoadImageW(
            hInst, MAKEINTRESOURCEW(101), IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"IDLineViewerNoticeDialog";
        RegisterClassExW(&wc);
        sRegistered = true;
    }

    // Count lines in body so dialog grows gracefully for longer messages
    int lineCount = 1;
    for (wchar_t ch : body) {
        if (ch == L'\n') ++lineCount;
    }
    const int clientW = Si(400.0f);
    const int clientH = Si(std::clamp(158.0f + std::max(0, lineCount - 2) * 20.0f, 158.0f, 260.0f));

    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    DWORD exStyle = WS_EX_DLGMODALFRAME;
    RECT wr = {0, 0, clientW, clientH};
    AdjustWindowRectEx(&wr, style, FALSE, exStyle);
    const int winW = wr.right - wr.left;
    const int winH = wr.bottom - wr.top;

    int posX = 120, posY = 120;
    RECT refRc;
    if (owner && GetWindowRect(owner, &refRc)) {
        posX = refRc.left + ((refRc.right - refRc.left) - winW) / 2;
        posY = refRc.top + ((refRc.bottom - refRc.top) - winH) / 2;
    } else {
        posX = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
        posY = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;
    }
    HMONITOR hMon = MonitorFromWindow(owner ? owner : GetDesktopWindow(), MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {sizeof(mi)};
    if (GetMonitorInfoW(hMon, &mi)) {
        posX = std::clamp(posX, static_cast<int>(mi.rcWork.left + 12),
                          static_cast<int>(std::max(mi.rcWork.left + 12L, mi.rcWork.right - winW - 12)));
        posY = std::clamp(posY, static_cast<int>(mi.rcWork.top + 12),
                          static_cast<int>(std::max(mi.rcWork.top + 12L, mi.rcWork.bottom - winH - 12)));
    }

    ThemedNoticeState state;
    state.headline = headline;
    state.body = body;
    state.isError = isError;

    HWND dlg = CreateWindowExW(
        exStyle, L"IDLineViewerNoticeDialog", title.c_str(), style,
        posX, posY, winW, winH, owner, nullptr, hInst, nullptr);
    if (!dlg) {
        MessageBoxW(owner, (headline + L"\n" + body).c_str(), title.c_str(),
                    MB_OK | (isError ? MB_ICONERROR : MB_ICONINFORMATION));
        return;
    }

    SetWindowLongPtrW(dlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&state));
    ApplyThemedTitleBar(dlg);

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(dlg, SW_SHOW);
    UpdateWindow(dlg);
    SetForegroundWindow(dlg);
    SetFocus(dlg);
    MessageBeep(isError ? MB_ICONHAND : MB_OK);

    MSG msg;
    while (!state.done && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (owner) {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
        SetActiveWindow(owner);
    }
    DestroyWindow(dlg);
}

static void DrawThemedMenuIcon(
    Gdiplus::Graphics& g,
    ThemedMenuIcon icon,
    float cx, float cy, float s,
    const Gdiplus::Color& col)
{
    Gdiplus::Pen p(col, Sf(1.55f));
    p.SetStartCap(Gdiplus::LineCapRound);
    p.SetEndCap(Gdiplus::LineCapRound);
    p.SetLineJoin(Gdiplus::LineJoinRound);
    Gdiplus::SolidBrush br(col);
    const float r = s * 0.44f;

    switch (icon) {
        case ThemedMenuIcon::Locate:
            g.DrawEllipse(&p, cx - r * 0.72f, cy - r * 0.72f, r * 1.44f, r * 1.44f);
            g.DrawLine(&p, cx, cy - r * 1.15f, cx, cy - r * 0.45f);
            g.DrawLine(&p, cx, cy + r * 0.45f, cx, cy + r * 1.15f);
            g.DrawLine(&p, cx - r * 1.15f, cy, cx - r * 0.45f, cy);
            g.DrawLine(&p, cx + r * 0.45f, cy, cx + r * 1.15f, cy);
            break;
        case ThemedMenuIcon::Hide:
            // Eye with diagonal slash
            g.DrawArc(&p, cx - r * 1.1f, cy - r * 0.65f, r * 2.2f, r * 1.3f, 200.0f, 140.0f);
            g.DrawArc(&p, cx - r * 1.1f, cy - r * 0.65f, r * 2.2f, r * 1.3f, 20.0f, 140.0f);
            g.DrawLine(&p, cx - r * 0.95f, cy + r * 0.85f, cx + r * 0.95f, cy - r * 0.85f);
            break;
        case ThemedMenuIcon::Isolate: {
            // Focus frame around solid dot
            const float b = r * 0.95f;
            const float t = r * 0.48f;
            g.DrawLine(&p, cx - b, cy - b + t, cx - b, cy - b);
            g.DrawLine(&p, cx - b, cy - b, cx - b + t, cy - b);
            g.DrawLine(&p, cx + b - t, cy - b, cx + b, cy - b);
            g.DrawLine(&p, cx + b, cy - b, cx + b, cy - b + t);
            g.DrawLine(&p, cx - b, cy + b - t, cx - b, cy + b);
            g.DrawLine(&p, cx - b, cy + b, cx - b + t, cy + b);
            g.DrawLine(&p, cx + b - t, cy + b, cx + b, cy + b);
            g.DrawLine(&p, cx + b, cy + b, cx + b, cy + b - t);
            g.FillEllipse(&br, cx - r * 0.34f, cy - r * 0.34f, r * 0.68f, r * 0.68f);
            break;
        }
        case ThemedMenuIcon::Measure: {
            // Diagonal ruler with tick marks
            const float d = r * 0.92f;
            g.DrawLine(&p, cx - d, cy + d * 0.45f, cx + d, cy - d * 0.45f);
            g.DrawLine(&p, cx - d, cy + d * 0.45f - Sf(3.0f), cx - d, cy + d * 0.45f + Sf(3.0f));
            g.DrawLine(&p, cx + d, cy - d * 0.45f - Sf(3.0f), cx + d, cy - d * 0.45f + Sf(3.0f));
            g.DrawLine(&p, cx, cy - Sf(2.2f), cx, cy + Sf(2.2f));
            break;
        }
        case ThemedMenuIcon::ShowAll:
            // Open eye
            g.DrawArc(&p, cx - r * 1.15f, cy - r * 0.7f, r * 2.3f, r * 1.4f, 195.0f, 150.0f);
            g.DrawArc(&p, cx - r * 1.15f, cy - r * 0.7f, r * 2.3f, r * 1.4f, 15.0f, 150.0f);
            g.FillEllipse(&br, cx - r * 0.32f, cy - r * 0.32f, r * 0.64f, r * 0.64f);
            break;
        case ThemedMenuIcon::ClearSel:
            g.DrawLine(&p, cx - r * 0.75f, cy - r * 0.75f, cx + r * 0.75f, cy + r * 0.75f);
            g.DrawLine(&p, cx + r * 0.75f, cy - r * 0.75f, cx - r * 0.75f, cy + r * 0.75f);
            break;
        case ThemedMenuIcon::CopyImg:
        case ThemedMenuIcon::CopyPng:
        case ThemedMenuIcon::CopyLine: {
            Gdiplus::GraphicsPath back, front;
            AddRoundRect(back, cx - r * 0.35f, cy - r * 0.95f, r * 1.25f, r * 1.35f, Sf(2.0f));
            AddRoundRect(front, cx - r * 0.90f, cy - r * 0.40f, r * 1.25f, r * 1.35f, Sf(2.0f));
            g.DrawPath(&p, &back);
            if (icon == ThemedMenuIcon::CopyPng) {
                Gdiplus::Pen dashP(col, Sf(1.45f));
                dashP.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawPath(&dashP, &front);
            } else {
                g.DrawPath(&p, &front);
            }
            break;
        }
        case ThemedMenuIcon::Transparent: {
            // Dashed translucent diamond / ghost cube silhouette
            Gdiplus::Pen dashP(col, Sf(1.45f));
            dashP.SetDashStyle(Gdiplus::DashStyleDash);
            Gdiplus::PointF hex[6] = {
                {cx,            cy - r * 1.05f},
                {cx + r * 0.92f, cy - r * 0.50f},
                {cx + r * 0.92f, cy + r * 0.50f},
                {cx,            cy + r * 1.05f},
                {cx - r * 0.92f, cy + r * 0.50f},
                {cx - r * 0.92f, cy - r * 0.50f}
            };
            Gdiplus::SolidBrush ghostBr(Gdiplus::Color(48, col.GetR(), col.GetG(), col.GetB()));
            g.FillPolygon(&ghostBr, hex, 6);
            g.DrawPolygon(&dashP, hex, 6);
            g.DrawLine(&p, cx, cy, cx, cy + r * 0.95f);
            break;
        }
        case ThemedMenuIcon::ExportVec: {
            // Bezier pen curve with anchor nodes
            const float d = r * 0.95f;
            g.DrawBezier(&p,
                         cx - d, cy + d * 0.55f,
                         cx - d * 0.35f, cy - d * 0.95f,
                         cx + d * 0.35f, cy + d * 0.95f,
                         cx + d, cy - d * 0.55f);
            g.FillRectangle(&br, cx - d - Sf(1.8f), cy + d * 0.55f - Sf(1.8f), Sf(3.6f), Sf(3.6f));
            g.FillRectangle(&br, cx + d - Sf(1.8f), cy - d * 0.55f - Sf(1.8f), Sf(3.6f), Sf(3.6f));
            break;
        }
        default:
            break;
    }
}

struct ThemedPopupState {
    std::vector<ThemedMenuItem> items;
    std::vector<UiRect> itemRects;
    int hoverIdx = -1;
    UINT chosenId = 0;
    bool done = false;
    bool tracking = false;
};

static LRESULT CALLBACK ThemedPopupWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ThemedPopupState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_SETCURSOR:
            if (st && LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, st->hoverIdx >= 0 ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        case WM_MOUSEMOVE: {
            if (!st) return 0;
            if (!st->tracking) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                st->tracking = true;
            }
            float mx = static_cast<float>(GET_X_LPARAM(lParam));
            float my = static_cast<float>(GET_Y_LPARAM(lParam));
            int hit = -1;
            for (int i = 0; i < static_cast<int>(st->items.size()); ++i) {
                if (st->items[static_cast<size_t>(i)].id != 0 &&
                    st->itemRects[static_cast<size_t>(i)].Contains(mx, my)) {
                    hit = i;
                    break;
                }
            }
            if (hit != st->hoverIdx) {
                st->hoverIdx = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            if (st) {
                st->tracking = false;
                if (st->hoverIdx != -1) {
                    st->hoverIdx = -1;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP: {
            if (!st) return 0;
            float mx = static_cast<float>(GET_X_LPARAM(lParam));
            float my = static_cast<float>(GET_Y_LPARAM(lParam));
            for (int i = 0; i < static_cast<int>(st->items.size()); ++i) {
                if (st->items[static_cast<size_t>(i)].id != 0 &&
                    st->itemRects[static_cast<size_t>(i)].Contains(mx, my)) {
                    st->chosenId = st->items[static_cast<size_t>(i)].id;
                    st->done = true;
                    return 0;
                }
            }
            return 0;
        }
        case WM_RBUTTONDOWN:
            if (st) st->done = true;
            return 0;
        case WM_KEYDOWN:
            if (st && wParam == VK_ESCAPE) {
                st->done = true;
                return 0;
            }
            break;
        case WM_ACTIVATE:
            if (st && LOWORD(wParam) == WA_INACTIVE) {
                st->done = true;
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            int w = std::max(1, static_cast<int>(rc.right - rc.left));
            int h = std::max(1, static_cast<int>(rc.bottom - rc.top));

            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
            HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

            {
                Gdiplus::Graphics g(memDC);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
                g.Clear(kColCardBg);

                const float rad = Sf(12.0f);
                UiRect bdRc = {0.75f, 0.75f, static_cast<float>(w) - 1.5f, static_cast<float>(h) - 1.5f};
                DrawRoundRectBorder(g, bdRc, rad - 0.5f, kColCardBorder, Sf(1.4f));

                if (st) {
                    Gdiplus::FontFamily ff(L"Microsoft JhengHei");
                    Gdiplus::Font fItem(&ff, Sf(12.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                    Gdiplus::StringFormat sf;
                    sf.SetAlignment(Gdiplus::StringAlignmentNear);
                    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                    sf.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                    sf.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

                    Gdiplus::Pen sepPen(kColDivider, Sf(1.0f));

                    for (int i = 0; i < static_cast<int>(st->items.size()); ++i) {
                        const auto& it = st->items[static_cast<size_t>(i)];
                        const auto& ir = st->itemRects[static_cast<size_t>(i)];
                        if (it.id == 0) {
                            float sy = ir.y + ir.h * 0.5f;
                            g.DrawLine(&sepPen, Sf(12.0f), sy, static_cast<float>(w) - Sf(12.0f), sy);
                            continue;
                        }

                        const bool hov = (i == st->hoverIdx);
                        if (hov) {
                            FillRoundRect(g, ir, Sf(8.0f), it.accent ? kColOrange : kColOrangeSoft);
                        } else if (it.accent) {
                            FillRoundRect(g, ir, Sf(8.0f), Gdiplus::Color(255, 255, 241, 230));
                        }

                        Gdiplus::Color iconCol = (hov && it.accent)
                                                     ? kColWhite
                                                     : ((hov || it.accent) ? kColOrange : kColSection);
                        Gdiplus::Color textCol = (hov && it.accent)
                                                     ? kColWhite
                                                     : ((hov || it.accent) ? kColOrangeText : kColDark);

                        DrawThemedMenuIcon(g, it.icon, ir.x + Sf(16.0f), ir.y + ir.h * 0.5f, Sf(13.0f), iconCol);

                        Gdiplus::SolidBrush txBr(textCol);
                        g.DrawString(it.label.c_str(), -1, &fItem,
                                     Gdiplus::RectF(ir.x + Sf(30.0f), ir.y, ir.w - Sf(38.0f), ir.h),
                                     &sf, &txBr);
                    }
                }
            }

            BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);
            EndPaint(hwnd, &ps);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static UINT ShowThemedPopupMenu(
    HWND owner,
    POINT screenPt,
    const std::vector<ThemedMenuItem>& items,
    bool alignRight = false)
{
    if (items.empty()) return 0;

    static bool regPopup = false;
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    if (!regPopup) {
        WNDCLASSW wc = {};
        wc.style = CS_DROPSHADOW;
        wc.lpfnWndProc = ThemedPopupWndProc;
        wc.hInstance = hInst;
        wc.lpszClassName = L"IDLineViewerThemedPopup";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassW(&wc);
        regPopup = true;
    }

    // Measure text width cleanly using GDI+
    float maxTextW = Sf(150.0f);
    {
        HDC scrDC = GetDC(nullptr);
        if (scrDC) {
            Gdiplus::Graphics g(scrDC);
            Gdiplus::FontFamily ff(L"Microsoft JhengHei");
            Gdiplus::Font fItem(&ff, Sf(12.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::StringFormat sf;
            sf.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            for (const auto& it : items) {
                if (it.id == 0) continue;
                Gdiplus::RectF box;
                g.MeasureString(it.label.c_str(), -1, &fItem, Gdiplus::PointF(0, 0), &sf, &box);
                maxTextW = std::max(maxTextW, box.Width);
            }
            ReleaseDC(nullptr, scrDC);
        }
    }

    const float padX = Sf(6.0f);
    const float padY = Sf(6.0f);
    const float rowH = Sf(32.0f);
    const float sepH = Sf(9.0f);
    const int popW = static_cast<int>(std::lround(std::clamp(maxTextW + Sf(58.0f), Sf(204.0f), Sf(356.0f))));

    ThemedPopupState st;
    st.items = items;
    st.itemRects.reserve(items.size());

    float y = padY;
    for (const auto& it : items) {
        if (it.id == 0) {
            st.itemRects.push_back({padX, y, static_cast<float>(popW) - padX * 2.0f, sepH});
            y += sepH;
        } else {
            st.itemRects.push_back({padX, y, static_cast<float>(popW) - padX * 2.0f, rowH});
            y += rowH;
        }
    }
    const int popH = static_cast<int>(std::lround(y + padY));

    int px = alignRight ? (screenPt.x - popW) : screenPt.x;
    int py = screenPt.y;

    HMONITOR hMon = MonitorFromPoint(screenPt, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {sizeof(mi)};
    if (GetMonitorInfoW(hMon, &mi)) {
        if (px + popW > mi.rcWork.right - 8) px = static_cast<int>(mi.rcWork.right) - popW - 8;
        if (px < mi.rcWork.left + 8) px = static_cast<int>(mi.rcWork.left) + 8;
        if (py + popH > mi.rcWork.bottom - 8) py = screenPt.y - popH;
        if (py < mi.rcWork.top + 8) py = static_cast<int>(mi.rcWork.top) + 8;
    }

    HWND popup = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"IDLineViewerThemedPopup", L"",
        WS_POPUP | WS_CLIPSIBLINGS,
        px, py, popW, popH,
        owner, nullptr, hInst, nullptr);
    if (!popup) return 0;

    SetWindowLongPtrW(popup, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&st));
    const int rPx = Si(24.0f);
    HRGN rgn = CreateRoundRectRgn(0, 0, popW + 1, popH + 1, rPx, rPx);
    SetWindowRgn(popup, rgn, TRUE);

    ShowWindow(popup, SW_SHOW);
    UpdateWindow(popup);
    SetForegroundWindow(popup);

    MSG msg;
    while (!st.done && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN ||
            msg.message == WM_MBUTTONDOWN || msg.message == WM_NCLBUTTONDOWN ||
            msg.message == WM_NCRBUTTONDOWN) {
            if (msg.hwnd != popup) {
                st.done = true;
                break;
            }
        }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            st.done = true;
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    DestroyWindow(popup);
    if (owner) {
        SetForegroundWindow(owner);
    }
    return st.chosenId;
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
    Gdiplus::RectF tr(rc.x, rc.y, rc.w - Sf(42.0f), rc.h);
    g.DrawString(label.c_str(), -1, &font, tr, &sf, &txtBr);

    float sw = Sf(34.0f);
    float sh = Sf(18.0f);
    UiRect swRc = {rc.x + rc.w - sw, rc.y + (rc.h - sh) * 0.5f, sw, sh};
    FillRoundRect(g, swRc, sh * 0.5f, checked ? kColOrange : (hovered ? kColCardBorder : kColToggleOff));

    float knobD = Sf(12.5f);
    float knobPad = Sf(2.75f);
    float kx = checked ? (swRc.x + sw - knobPad - knobD) : (swRc.x + knobPad);
    float ky = swRc.y + knobPad;
    Gdiplus::SolidBrush knobBr(kColWhite);
    g.FillEllipse(&knobBr, kx, ky, knobD, knobD);
}

static void DrawCustomSlider(
    Gdiplus::Graphics& g,
    const UiRect& trackRc,
    const UiRect& badgeRc,
    float labelX, float labelY, float labelW,
    const std::wstring& title,
    float value, float minVal, float maxVal,
    bool active,
    bool badgeHovered,
    bool badgeEditing,
    bool muted,
    const Gdiplus::Font& labelFont,
    const Gdiplus::Font& badgeFont)
{
    Gdiplus::StringFormat sfNear;
    sfNear.SetAlignment(Gdiplus::StringAlignmentNear);
    sfNear.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush labelBr(muted ? Gdiplus::Color(255, 165, 150, 136) : kColDark);
    g.DrawString(title.c_str(), -1, &labelFont, Gdiplus::RectF(labelX, labelY, labelW - badgeRc.w - Sf(4.0f), Sf(19.0f)), &sfNear, &labelBr);

    if (badgeEditing) {
        FillRoundRect(g, badgeRc, Sf(9.0f), kColWhite);
        DrawRoundRectBorder(g, badgeRc, Sf(9.0f), kColOrange, Sf(1.8f));
    } else {
        Gdiplus::Color badgeBg = muted
                                     ? (badgeHovered ? kColWhite : kColSidebarBg)
                                     : (active ? kColOrange : (badgeHovered ? kColWhite : kColOrangeSoft));
        Gdiplus::Color badgeBd = (badgeHovered || active) ? kColOrange : kColCardBorder;
        Gdiplus::Color badgeTxt = muted
                                      ? (badgeHovered ? kColOrangeText : Gdiplus::Color(255, 165, 150, 136))
                                      : (active ? kColWhite : kColOrangeText);
        FillRoundRect(g, badgeRc, Sf(9.0f), badgeBg);
        DrawRoundRectBorder(g, badgeRc, Sf(9.0f), badgeBd, badgeHovered ? Sf(1.5f) : Sf(1.0f));
        std::wstring valStr = FormatFloat1(value) + L" px";
        Gdiplus::StringFormat sfCenter;
        sfCenter.SetAlignment(Gdiplus::StringAlignmentCenter);
        sfCenter.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush badgeTxtBr(badgeTxt);
        g.DrawString(valStr.c_str(), -1, &badgeFont, Gdiplus::RectF(badgeRc.x, badgeRc.y, badgeRc.w, badgeRc.h), &sfCenter, &badgeTxtBr);
    }

    FillRoundRect(g, trackRc, trackRc.h * 0.5f, kColTrackBg);

    Gdiplus::Color accentCol = muted ? kColToggleOff : kColOrange;
    float t = std::clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f);
    float fillW = std::max(trackRc.h, trackRc.w * t);
    if (t > 0.001f) {
        UiRect fillRc = {trackRc.x, trackRc.y, fillW, trackRc.h};
        FillRoundRect(g, fillRc, trackRc.h * 0.5f, accentCol);
    }

    float cx = trackRc.x + trackRc.w * t;
    float cy = trackRc.y + trackRc.h * 0.5f;
    float r = active ? Sf(9.0f) : Sf(7.5f);

    if (active && !muted) {
        Gdiplus::SolidBrush haloBr(Gdiplus::Color(55, 242, 92, 25));
        g.FillEllipse(&haloBr, cx - r - Sf(3.0f), cy - r - Sf(3.0f), (r + Sf(3.0f)) * 2.0f, (r + Sf(3.0f)) * 2.0f);
    }
    Gdiplus::SolidBrush whiteBr(kColWhite);
    Gdiplus::Pen ringPen(accentCol, Sf(2.3f));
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

    g.DrawString(num.c_str(), -1, &numFont, Gdiplus::RectF(x, y, Sf(22.0f), Sf(17.0f)), &sf, &orangeBr);
    g.DrawString(title.c_str(), -1, &titleFont, Gdiplus::RectF(x + Sf(21.0f), y, Sf(220.0f), Sf(17.0f)), &sf, &secBr);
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

        // Bold high-legibility Microsoft JhengHei (微軟正黑體) for UI + Heavy Black font for "ID LineViewer" brand
        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::FontFamily ffBrand(L"Segoe UI Black");
        const Gdiplus::FontFamily* brandFam = ffBrand.IsAvailable() ? &ffBrand : nullptr;
        Gdiplus::FontFamily ffArialBlack(L"Arial Black");
        if (!brandFam) brandFam = ffArialBlack.IsAvailable() ? &ffArialBlack : &ff;

        Gdiplus::Font fBrand(brandFam, Sf(18.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fTag(&ff, Sf(10.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBtnPrimary(&ff, Sf(13.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBtn(&ff, Sf(12.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fLabel(&ff, Sf(12.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fMiniPill(&ff, Sf(11.2f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fSecNum(&ff, Sf(11.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fSecTitle(&ff, Sf(11.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBadge(&ff, Sf(11.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fInfo(&ff, Sf(11.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        const auto& L = g_app.layout;
        const float pad = Sf(14.0f);
        const float cPad = Sf(11.0f);
        const float headerY = Sf(9.0f) - g_app.panelScrollY;

        Gdiplus::StringFormat sfLeft;
        sfLeft.SetAlignment(Gdiplus::StringAlignmentNear);
        sfLeft.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::StringFormat sfStatus;
        sfStatus.SetAlignment(Gdiplus::StringAlignmentNear);
        sfStatus.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sfStatus.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sfStatus.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        Gdiplus::StringFormat sfCenter;
        sfCenter.SetAlignment(Gdiplus::StringAlignmentCenter);
        sfCenter.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::StringFormat sfRight;
        sfRight.SetAlignment(Gdiplus::StringAlignmentFar);
        sfRight.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        Gdiplus::SolidBrush darkBr(kColDark);
        Gdiplus::SolidBrush whiteBr(kColWhite);
        Gdiplus::SolidBrush orangeBr(kColOrange);

        // 1. Brand header with matching-orientation pixel cat badge + extra-bold "ID LineViewer"
        float titleX = pad;
        if (g_app.catSprite) {
            UiRect miniBg = {pad, headerY + Sf(1.0f), Sf(26.0f), Sf(26.0f)};
            FillRoundRect(g, miniBg, Sf(7.5f), kColOrange);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.DrawImage(g_app.catSprite, miniBg.x + Sf(2.5f), miniBg.y + Sf(2.5f), Sf(21.0f), Sf(21.0f));
            titleX += Sf(32.0f);
        }

        const wchar_t* brandTitle = L"ID LineViewer";
        Gdiplus::RectF brandBox(titleX, headerY, Sf(180.0f), Sf(28.0f));
        Gdiplus::RectF measuredBrand;
        g.MeasureString(brandTitle, -1, &fBrand, brandBox, &sfLeft, &measuredBrand);
        g.DrawString(brandTitle, -1, &fBrand, brandBox, &sfLeft, &darkBr);

        float badgeX = std::min(static_cast<float>(w) - pad - Sf(44.0f), titleX + measuredBrand.Width + Sf(6.0f));
        UiRect occtBadge = {badgeX, headerY + Sf(5.0f), Sf(44.0f), Sf(18.0f)};
        FillRoundRect(g, occtBadge, Sf(9.0f), kColOrange);
        g.DrawString(L"OCCT", -1, &fTag, Gdiplus::RectF(occtBadge.x, occtBadge.y, occtBadge.w, occtBadge.h), &sfCenter, &whiteBr);

        // 2. Live Status / Flat 2D Walking Cat Progress Bar (ZERO text overlap!)
        if (g_app.isLoading.load()) {
            double prog = std::clamp(g_app.loadProgress.load(std::memory_order_relaxed), 0.0, 1.0);
            int pct = static_cast<int>(std::lround(prog * 100.0));

            FillRoundRect(g, L.statusPill, Sf(13.0f), kColCardBg);
            DrawRoundRectBorder(g, L.statusPill, Sf(13.0f), kColOrange, Sf(1.5f));

            // Top row (y+3 .. y+20): clean single-line Chinese stage text + right-aligned bold orange %
            g.DrawString(g_app.statusBadgeText.c_str(), -1, &fBadge,
                         Gdiplus::RectF(L.statusPill.x + Sf(10.0f), L.statusPill.y + Sf(3.0f),
                                        L.statusPill.w - Sf(56.0f), Sf(17.0f)),
                         &sfStatus, &darkBr);

            std::wstring pctStr = std::to_wstring(pct) + L"%";
            g.DrawString(pctStr.c_str(), -1, &fBadge,
                         Gdiplus::RectF(L.statusPill.x + L.statusPill.w - Sf(48.0f), L.statusPill.y + Sf(3.0f),
                                        Sf(38.0f), Sf(17.0f)),
                         &sfRight, &orangeBr);

            // Dedicated lower walking cat runway (y+24 .. y+58, cleanly separated from top text!)
            const float trackX = L.statusPill.x + Sf(12.0f);
            const float trackW = L.statusPill.w - Sf(24.0f);
            const float trackY = L.statusPill.y + Sf(49.0f);
            const float trackH = Sf(6.0f);
            UiRect trackRc = {trackX, trackY, trackW, trackH};
            FillRoundRect(g, trackRc, trackH * 0.5f, kColTrackBg);

            const float fillW = std::max(trackH, static_cast<float>(trackW * prog));
            UiRect fillRc = {trackX, trackY, fillW, trackH};
            FillRoundRect(g, fillRc, trackH * 0.5f, kColOrange);

            // Cute trailing paw-print dots inside filled orange progress bar
            const float catX = trackX + std::clamp(static_cast<float>(trackW * prog), Sf(16.0f), trackW - Sf(14.0f));
            Gdiplus::SolidBrush trailBr(Gdiplus::Color(215, 255, 251, 245));
            for (float px = trackX + Sf(6.0f); px < catX - Sf(15.0f); px += Sf(11.0f)) {
                g.FillEllipse(&trailBr, px - Sf(1.4f), trackY + Sf(1.6f), Sf(2.8f), Sf(2.8f));
            }

            // Flat 2D side-view walking cat right on top of the track (never touches top text!)
            DrawFlatWalkingCat(g, catX, trackY + Sf(1.0f), g_app.loadAnimTick);
        } else {
            FillRoundRect(g, L.statusPill, L.statusPill.h * 0.5f, g_app.statusBusy ? kColOrange : kColDark);
            float dotD = Sf(8.0f);
            Gdiplus::SolidBrush dotBr(g_app.statusBusy ? kColWhite : kColOrange);
            g.FillEllipse(&dotBr, L.statusPill.x + Sf(11.0f), L.statusPill.y + (L.statusPill.h - dotD) * 0.5f, dotD, dotD);
            g.DrawString(g_app.statusBadgeText.c_str(), -1, &fBadge,
                         Gdiplus::RectF(L.statusPill.x + Sf(25.0f), L.statusPill.y, L.statusPill.w - Sf(36.0f), L.statusPill.h),
                         &sfStatus, &whiteBr);
        }

        // 3. Primary Open 3D Model Button (STEP / IGES / STL / 3MF)
        auto isHov = [](UiItemId id) { return g_app.hoverItem == id || g_app.pressedItem == id; };

        DrawPillButton(g, L.btnOpen, L"匯入 3D 檔案 (STEP/IGES/STL/3MF)", fBtn,
                       isHov(UiItemId::BtnOpen) ? kColOrangeHover : kColOrange,
                       kColOrange, kColWhite, false);

        // 3.5 Equal-weight Big-Icon Mode Switcher (Line-Art Mode vs Pure STEP Viewer Mode)
        DrawModeCardButton(
            g, L.btnModeLineArt, true, g_app.lineArtMode, isHov(UiItemId::ModeLineArt),
            L"線稿模式", L"外框與粗細", fBtn, fTag);
        DrawModeCardButton(
            g, L.btnModePureViewer, false, !g_app.lineArtMode, isHov(UiItemId::ModePureViewer),
            L"純瀏覽模式", L"極速 3D 檢視", fBtn, fTag);

        // 4. Card 01: Line Weights + 4-Mode Perspective Outer Style Selector (shown in Line-Art mode)
        if (g_app.lineArtMode && L.cardWeights.h > 1.0f) {
            FillRoundRect(g, L.cardWeights, Sf(15.0f), kColCardBg);
            DrawRoundRectBorder(g, L.cardWeights, Sf(15.0f), kColCardBorder, 1.2f);
            DrawSectionHeader(g, L.cardWeights.x + cPad, L.cardWeights.y + Sf(7.0f), L"01", L"線稿粗細與透視質感", fSecNum, fSecTitle);

            DrawCustomSlider(
                g, L.sliderOuterTrack, L.outerValueBadge,
                L.cardWeights.x + cPad, L.cardWeights.y + Sf(27.0f), L.cardWeights.w - cPad * 2.0f,
                L"最外圍輪廓 (Outer)", g_app.outerWidth, 0.0f, 12.0f,
                g_app.hoverItem == UiItemId::SliderOuter || g_app.draggingSlider == UiItemId::SliderOuter,
                g_app.hoverItem == UiItemId::EditOuterPx,
                g_app.editingSlider == UiItemId::EditOuterPx,
                false,
                fLabel, fBadge);

            auto drawStylePill = [&](const UiRect& r, UiItemId id, OuterLineStyle st, const std::wstring& txt) {
                bool sel = (g_app.outerStyle == st);
                bool hov = isHov(id);
                Gdiplus::Color bg = sel ? kColDark : (hov ? kColOrangeSoft : kColSidebarBg);
                Gdiplus::Color bd = sel ? kColDark : (hov ? kColOrange : kColCardBorder);
                Gdiplus::Color tc = sel ? kColWhite : (hov ? kColOrangeText : kColDark);
                DrawPillButton(g, r, txt, fMiniPill, bg, bd, tc, !sel);
            };
            drawStylePill(L.btnStyleHybrid,  UiItemId::StyleHybrid,  OuterLineStyle::Hybrid,  L"綜合");
            drawStylePill(L.btnStyleDepth,   UiItemId::StyleDepth,   OuterLineStyle::Depth,   L"近粗遠細");
            drawStylePill(L.btnStyleLight,   UiItemId::StyleLight,   OuterLineStyle::Light,   L"光影");
            drawStylePill(L.btnStyleUniform, UiItemId::StyleUniform, OuterLineStyle::Uniform, L"均勻");

            DrawCustomSlider(
                g, L.sliderInnerTrack, L.innerValueBadge,
                L.cardWeights.x + cPad, L.cardWeights.y + Sf(105.0f), L.cardWeights.w - cPad * 2.0f,
                L"內部特徵線 (Inner)", g_app.innerWidth, 0.0f, 5.0f,
                g_app.hoverItem == UiItemId::SliderInner || g_app.draggingSlider == UiItemId::SliderInner,
                g_app.hoverItem == UiItemId::EditInnerPx,
                g_app.editingSlider == UiItemId::EditInnerPx,
                false,
                fLabel, fBadge);
        }

        // 5. Card 02 (or 01 in Pure Viewer mode): Appearance & Display Options
        const wchar_t* secDispNum = g_app.lineArtMode ? L"02" : L"01";
        const wchar_t* secExpNum  = g_app.lineArtMode ? L"03" : L"02";
        FillRoundRect(g, L.cardDisplay, Sf(15.0f), kColCardBg);
        DrawRoundRectBorder(g, L.cardDisplay, Sf(15.0f), kColCardBorder, 1.2f);
        DrawSectionHeader(g, L.cardDisplay.x + cPad, L.cardDisplay.y + Sf(7.0f), secDispNum, L"模型上色與顯示", fSecNum, fSecTitle);

        DrawToggleRow(g, L.toggleStepColor, L"保留原模型內嵌上色", g_app.showStepColors,
                      g_app.hoverItem == UiItemId::ToggleStepColor, fLabel);
        DrawToggleRow(g, L.toggleShading,   L"立體柔和陰影 (Shading)", g_app.enableShading,
                      g_app.hoverItem == UiItemId::ToggleShading, fLabel);

        // 6. Card 03 (or 02 in Pure Viewer mode): High-Res PNG + True Vector Export Options
        FillRoundRect(g, L.cardExport, Sf(15.0f), kColCardBg);
        DrawRoundRectBorder(g, L.cardExport, Sf(15.0f), kColCardBorder, 1.2f);
        DrawSectionHeader(g, L.cardExport.x + cPad, L.cardExport.y + Sf(7.0f), secExpNum, L"匯出 PNG 與向量線稿", fSecNum, fSecTitle);

        DrawToggleRow(g, L.toggleTransparent, L"去背透明底匯出", g_app.transparentExport,
                      g_app.hoverItem == UiItemId::ToggleTransparent, fLabel);
        DrawToggleRow(g, L.togglePureLineArt, L"純線稿無底色 (僅留黑線)", g_app.pureLineArtExport,
                      g_app.hoverItem == UiItemId::TogglePureLineArt, fLabel);

        DrawPillButton(g, L.btnExport, L"匯出高解析 PNG", fBtnPrimary,
                       isHov(UiItemId::BtnExport) ? kColDarkHover : kColDark,
                       kColDark, kColWhite, false, true);

        const bool vecHov = isHov(UiItemId::BtnExportVector);
        const wchar_t* vecTxt = g_app.isExportingVector.load()
                                    ? L"向量線稿運算中..."
                                    : L"匯出向量線稿 (SVG / PDF / DXF) ▾";
        DrawPillButton(g, L.btnExportVector, vecTxt, fMiniPill,
                       vecHov ? kColOrangeSoft : kColSidebarBg,
                       vecHov ? kColOrange : kColCardBorder,
                       vecHov ? kColOrangeText : kColDark, true);

        // 7. Footer Model Info & Double-Click File Association Button
        FillRoundRect(g, L.cardInfo, Sf(13.0f), kColFooterBg);
        Gdiplus::SolidBrush infoBr(kColInfoText);
        Gdiplus::StringFormat sfWrap;
        sfWrap.SetAlignment(Gdiplus::StringAlignmentNear);
        sfWrap.SetLineAlignment(Gdiplus::StringAlignmentNear);
        Gdiplus::RectF infoRc(
            L.cardInfo.x + Sf(9.0f), L.cardInfo.y + Sf(7.0f),
            L.cardInfo.w - Sf(18.0f), std::max(Sf(24.0f), L.cardInfo.h - Sf(42.0f)));
        g.DrawString(g_app.modelInfoText.c_str(), -1, &fInfo, infoRc, &sfWrap, &infoBr);

        const bool assocHov = isHov(UiItemId::BtnFileAssoc);
        if (g_app.fileAssocEnabled) {
            DrawPillButton(g, L.btnFileAssoc, L"✓ 已啟用雙擊開檔 (點擊取消)", fMiniPill,
                           assocHov ? Gdiplus::Color(255, 224, 240, 226) : Gdiplus::Color(255, 236, 248, 238),
                           Gdiplus::Color(255, 76, 152, 88),
                           Gdiplus::Color(255, 36, 108, 48), true);
        } else {
            DrawPillButton(g, L.btnFileAssoc, L"設為雙擊預設開啟 (STEP/IGES/STL/3MF)", fMiniPill,
                           assocHov ? kColOrangeSoft : kColCardBg,
                           assocHov ? kColOrange : kColCardBorder,
                           assocHov ? kColOrangeText : kColDark, true);
        }

        // Subtle warm scrollbar thumb if sidebar overflows shorter screens
        if (g_app.panelMaxScroll > 1.0f) {
            float totalH = static_cast<float>(h) + g_app.panelMaxScroll;
            float thumbH = std::max(Sf(28.0f), static_cast<float>(h) * (static_cast<float>(h) / totalH));
            float thumbY = (g_app.panelScrollY / g_app.panelMaxScroll) * (static_cast<float>(h) - thumbH - Sf(8.0f)) + Sf(4.0f);
            UiRect thumbRc = {static_cast<float>(w) - Sf(6.0f), thumbY, Sf(4.0f), thumbH};
            FillRoundRect(g, thumbRc, Sf(2.0f), Gdiplus::Color(150, 200, 175, 150));
        }
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static void UpdateSliderFromMouseX(UiItemId sliderId, float mx, bool isRelease = false) {
    if (g_app.isLoading.load()) return;
    const auto& L = g_app.layout;
    SafeInvoke([&]() {
        if (sliderId == UiItemId::SliderOuter) {
            float t = std::clamp((mx - L.sliderOuterTrack.x) / std::max(1.0f, L.sliderOuterTrack.w), 0.0f, 1.0f);
            float newVal = std::round(t * 120.0f) / 10.0f;
            bool wokeLineArt = false;
            if (!g_app.lineArtMode) {
                g_app.lineArtMode = true;
                wokeLineArt = true;
                RepaintTopBarNow();
            }
            if (std::fabs(newVal - g_app.outerWidth) > 0.01f || isRelease || wokeLineArt) {
                g_app.outerWidth = newVal;
                if (wokeLineArt) {
                    ApplyShapeAppearance(true, true);
                } else {
                    RecompositeFromCache(L"已套用｜外框 " + FormatFloat1(g_app.outerWidth) + L" px");
                }
                RepaintPanelNow();
            }
            if (isRelease) {
                PushHistorySnapshot(L"調整外框粗細");
            }
        } else if (sliderId == UiItemId::SliderInner) {
            float t = std::clamp((mx - L.sliderInnerTrack.x) / std::max(1.0f, L.sliderInnerTrack.w), 0.0f, 1.0f);
            float newVal = std::round(t * 50.0f) / 10.0f;
            bool changed = std::fabs(newVal - g_app.innerWidth) > 0.01f;
            if (changed) {
                g_app.innerWidth = newVal;
                SetStatusBadge(false, L"內線 " + FormatFloat1(g_app.innerWidth) + L" px（放開更新）", true);
            }
            if (isRelease) {
                if (!g_app.lineArtMode) {
                    g_app.lineArtMode = true;
                    RepaintTopBarNow();
                }
                ApplyShapeAppearance(true, true);
                SetStatusBadge(false, L"已套用｜內線 " + FormatFloat1(g_app.innerWidth) + L" px", true);
                RepaintPanelNow();
                PushHistorySnapshot(L"調整內線粗細");
            }
        }
    });
}

static void CloseInlinePxEditor(bool commit) {
    if (!g_app.hwndInlineEdit || g_app.committingInlineEdit) return;
    g_app.committingInlineEdit = true;

    HWND hEdit = g_app.hwndInlineEdit;
    UiItemId which = g_app.editingSlider;
    wchar_t buf[64] = {};
    if (commit) {
        GetWindowTextW(hEdit, buf, 63);
    }

    g_app.hwndInlineEdit = nullptr;
    g_app.editingSlider = UiItemId::None;
    g_app.origInlineEditProc = nullptr;
    DestroyWindow(hEdit);

    if (commit && (which == UiItemId::EditOuterPx || which == UiItemId::EditInnerPx)) {
        // Trim leading whitespace and parse decimal number (tolerates trailing "px")
        const wchar_t* p = buf;
        while (*p == L' ' || *p == L'\t') ++p;
        wchar_t* endPtr = nullptr;
        double parsed = std::wcstod(p, &endPtr);
        if (endPtr != p && std::isfinite(parsed)) {
            SafeInvoke([&]() {
                bool wokeLineArt = false;
                if (!g_app.lineArtMode) {
                    g_app.lineArtMode = true;
                    wokeLineArt = true;
                    RepaintTopBarNow();
                }
                if (which == UiItemId::EditOuterPx) {
                    float clamped = static_cast<float>(std::clamp(std::round(parsed * 10.0) / 10.0, 0.0, 12.0));
                    g_app.outerWidth = clamped;
                    if (wokeLineArt) {
                        ApplyShapeAppearance(true, true);
                    } else {
                        RecompositeFromCache(L"已套用｜外框 " + FormatFloat1(g_app.outerWidth) + L" px");
                    }
                    PushHistorySnapshot(L"輸入外框粗細");
                } else {
                    float clamped = static_cast<float>(std::clamp(std::round(parsed * 10.0) / 10.0, 0.0, 5.0));
                    g_app.innerWidth = clamped;
                    ApplyShapeAppearance(true, true);
                    SetStatusBadge(false, L"已套用｜內線 " + FormatFloat1(g_app.innerWidth) + L" px", true);
                    PushHistorySnapshot(L"輸入內線粗細");
                }
            });
        }
    }

    g_app.committingInlineEdit = false;
    if (g_app.hwndPanel) {
        InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
        UpdateWindow(g_app.hwndPanel);
    }
}

static LRESULT CALLBACK InlinePxEditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN) {
        if (wParam == VK_RETURN) {
            CloseInlinePxEditor(true);
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            CloseInlinePxEditor(false);
            return 0;
        }
    } else if (msg == WM_CHAR) {
        if (wParam == L'\r' || wParam == 0x1B) {
            return 0; // Suppress default Windows error beep on Enter/Esc in single-line EDIT
        }
    }
    if (g_app.origInlineEditProc) {
        return CallWindowProcW(g_app.origInlineEditProc, hwnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void OpenInlinePxEditor(UiItemId which) {
    if (g_app.isLoading.load() || !g_app.hwndPanel) return;
    if (which != UiItemId::EditOuterPx && which != UiItemId::EditInnerPx) return;

    if (g_app.hwndInlineEdit) {
        if (g_app.editingSlider == which) return;
        CloseInlinePxEditor(true);
    }

    const UiRect& badge = (which == UiItemId::EditOuterPx) ? g_app.layout.outerValueBadge : g_app.layout.innerValueBadge;
    const float curVal = (which == UiItemId::EditOuterPx) ? g_app.outerWidth : g_app.innerWidth;
    std::wstring initTxt = FormatFloat1(curVal);

    if (!g_app.hInlineEditFont) {
        g_app.hInlineEditFont = CreateFontW(
            -Si(12.0f), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft JhengHei");
    }
    if (!g_app.hInlineEditBg) {
        g_app.hInlineEditBg = CreateSolidBrush(RGB(255, 255, 255));
    }

    int ex = static_cast<int>(std::lround(badge.x + Sf(5.0f)));
    int ey = static_cast<int>(std::lround(badge.y + Sf(2.5f)));
    int ew = std::max(18, static_cast<int>(std::lround(badge.w - Sf(10.0f))));
    int eh = std::max(12, static_cast<int>(std::lround(badge.h - Sf(4.5f))));

    g_app.editingSlider = which;
    HWND hEdit = CreateWindowExW(
        0, L"EDIT", initTxt.c_str(),
        WS_CHILD | WS_VISIBLE | ES_CENTER | ES_AUTOHSCROLL,
        ex, ey, ew, eh,
        g_app.hwndPanel, reinterpret_cast<HMENU>(static_cast<INT_PTR>(9001)),
        GetModuleHandleW(nullptr), nullptr);
    if (!hEdit) {
        g_app.editingSlider = UiItemId::None;
        return;
    }

    g_app.hwndInlineEdit = hEdit;
    SendMessageW(hEdit, WM_SETFONT, reinterpret_cast<WPARAM>(g_app.hInlineEditFont), TRUE);
    SendMessageW(hEdit, EM_LIMITTEXT, 8, 0);
    g_app.origInlineEditProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(hEdit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(InlinePxEditSubclassProc)));

    InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
    UpdateWindow(g_app.hwndPanel);
    SetFocus(hEdit);
    SendMessageW(hEdit, EM_SETSEL, 0, -1);
}

static void HandlePanelMouseWheel(WPARAM wParam) {
    if (g_app.hwndInlineEdit) CloseInlinePxEditor(true);
    if (g_app.panelMaxScroll <= 0.5f || !g_app.hwndPanel) return;
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    float step = -static_cast<float>(delta) * Sf(0.35f);
    float next = std::clamp(g_app.panelScrollY + step, 0.0f, g_app.panelMaxScroll);
    if (std::fabs(next - g_app.panelScrollY) > 0.5f) {
        g_app.panelScrollY = next;
        InvalidateRect(g_app.hwndPanel, nullptr, FALSE);
    }
}

static void ExecutePanelClick(UiItemId item) {
    if (g_app.isLoading.load()) {
        SetStatusBadge(true, L"模型載入中，請稍候...", true);
        return;
    }

    std::wstring err;
    bool ok = SafeInvoke([&]() {
        auto applyOuterStyle = [&](OuterLineStyle st, const wchar_t* badgeMsg, const wchar_t* histLbl) {
            g_app.outerStyle = st;
            if (!g_app.lineArtMode) {
                g_app.lineArtMode = true;
                RepaintTopBarNow();
                ApplyShapeAppearance(true, true);
                SetStatusBadge(false, badgeMsg, true);
            } else {
                RecompositeFromCache(badgeMsg);
            }
            RepaintPanelNow();
            PushHistorySnapshot(histLbl);
        };

        switch (item) {
            case UiItemId::BtnOpen:
                OpenStepDialog();
                break;
            case UiItemId::ModeLineArt:
                SetLineArtMode(true, true);
                break;
            case UiItemId::ModePureViewer:
                SetLineArtMode(false, true);
                break;
            case UiItemId::StyleHybrid:
                applyOuterStyle(OuterLineStyle::Hybrid, L"已切換｜綜合透視質感", L"切換綜合透視");
                break;
            case UiItemId::StyleDepth:
                applyOuterStyle(OuterLineStyle::Depth, L"已切換｜近粗遠細透視", L"切換近粗遠細");
                break;
            case UiItemId::StyleLight:
                applyOuterStyle(OuterLineStyle::Light, L"已切換｜光影筆觸粗細", L"切換光影筆觸");
                break;
            case UiItemId::StyleUniform:
                applyOuterStyle(OuterLineStyle::Uniform, L"已切換｜均勻工程外框", L"切換均勻外框");
                break;
            case UiItemId::ToggleStepColor:
                g_app.showStepColors = !g_app.showStepColors;
                RepaintPanelNow();
                if (g_app.showStepColors && g_app.stepColors.empty()) {
                    SetStatusBadge(false, L"此模型無內嵌 STEP 顏色資料", true);
                } else {
                    ApplyShapeAppearance(true, true);
                }
                PushHistorySnapshot(g_app.showStepColors ? L"開啟 STEP 上色" : L"關閉 STEP 上色");
                break;
            case UiItemId::ToggleShading:
                g_app.enableShading = !g_app.enableShading;
                RepaintPanelNow();
                ApplyShapeAppearance(true, true);
                PushHistorySnapshot(g_app.enableShading ? L"開啟立體陰影" : L"關閉立體陰影");
                break;
            case UiItemId::ToggleTransparent:
                g_app.transparentExport = !g_app.transparentExport;
                SetStatusBadge(false, g_app.transparentExport ? L"匯出設定｜去背透明底" : L"匯出設定｜純白底", true);
                break;
            case UiItemId::TogglePureLineArt:
                g_app.pureLineArtExport = !g_app.pureLineArtExport;
                SetStatusBadge(false,
                               g_app.pureLineArtExport ? L"匯出設定｜純線稿無底色（僅留黑線）"
                                                       : L"匯出設定｜保留模型底色／陰影",
                               true);
                break;
            case UiItemId::BtnExport:
                SaveScreenshotDialog();
                break;
            case UiItemId::BtnExportVector: {
                constexpr UINT CMD_VEC_SVG = 401;
                constexpr UINT CMD_VEC_PDF = 402;
                constexpr UINT CMD_VEC_DXF = 403;
                std::vector<ThemedMenuItem> vecItems = {
                    {CMD_VEC_SVG, L"匯出 SVG 向量線稿（Illustrator / Figma）", ThemedMenuIcon::ExportVec, true},
                    {CMD_VEC_PDF, L"匯出 PDF 向量圖檔（簡報 / 提案列印）",     ThemedMenuIcon::ExportVec, false},
                    {CMD_VEC_DXF, L"匯出 DXF 工程向量（AutoCAD / Creo）",      ThemedMenuIcon::ExportVec, false}
                };
                POINT pt = {
                    static_cast<LONG>(std::lround(g_app.layout.btnExportVector.x)),
                    static_cast<LONG>(std::lround(g_app.layout.btnExportVector.y + g_app.layout.btnExportVector.h + Sf(4.0f)))
                };
                ClientToScreen(g_app.hwndPanel, &pt);
                UINT cmd = ShowThemedPopupMenu(g_app.hwndMain, pt, vecItems, false);
                if (cmd == CMD_VEC_SVG) {
                    StartVectorExportDialog(idlv::VectorExportFormat::SVG);
                } else if (cmd == CMD_VEC_PDF) {
                    StartVectorExportDialog(idlv::VectorExportFormat::PDF);
                } else if (cmd == CMD_VEC_DXF) {
                    StartVectorExportDialog(idlv::VectorExportFormat::DXF);
                }
                break;
            }
            case UiItemId::BtnFileAssoc: {
                std::wstring assocErr;
                if (g_app.fileAssocEnabled) {
                    if (idlv::UnregisterFileAssociations(assocErr)) {
                        g_app.fileAssocEnabled = idlv::IsFileAssocRegistered();
                        RepaintPanelNow();
                        SetStatusBadge(false, L"已取消雙擊開檔關聯", true);
                        ShowThemedNoticeDialog(
                            g_app.hwndMain, L"ID LineViewer OCCT", L"已取消預設開檔關聯",
                            L"已移除 .stp / .step / .igs / .iges / .stl / .3mf 的雙擊預設關聯。\n（此操作僅影響目前使用者，無需管理員權限）",
                            false);
                    } else {
                        ShowThemedNoticeDialog(g_app.hwndMain, L"ID LineViewer OCCT", L"取消關聯失敗", assocErr, true);
                    }
                } else {
                    if (idlv::RegisterFileAssociations(assocErr)) {
                        g_app.fileAssocEnabled = idlv::IsFileAssocRegistered();
                        RepaintPanelNow();
                        SetStatusBadge(false, L"已啟用雙擊開檔（STEP/IGES/STL/3MF）", true);
                        ShowThemedNoticeDialog(
                            g_app.hwndMain, L"ID LineViewer OCCT", L"已啟用雙擊開檔關聯",
                            L"已註冊目前使用者的雙擊開檔關聯：\n"
                            L"• STEP (.stp / .step)\n"
                            L"• IGES (.igs / .iges)\n"
                            L"• STL (.stl) 與 3MF (.3mf)\n\n"
                            L"之後在資料夾中直接雙擊 3D 檔案即可用本程式開啟！\n"
                            L"（若 Windows 曾鎖定其他預設程式，請對檔案右鍵 → 開啟檔案 → 選擇 ID LineViewer 即可）",
                            false);
                    } else {
                        ShowThemedNoticeDialog(g_app.hwndMain, L"ID LineViewer OCCT", L"設定雙擊開檔失敗", assocErr, true);
                    }
                }
                break;
            }
            default:
                break;
        }
    }, &err);

    if (!ok) {
        SetStatusBadge(false, L"操作發生例外（已安全保護）", true);
    }
}

static void HandleViewportPartLeftClick(int x, int y);
static void HandleViewportPartRightClick(int x, int y);

static void BeginPendingViewportClick(bool isLeft, int x, int y) {
    if (g_app.view.IsNull() || g_app.isLoading.load()) return;
    SetFocus(g_app.hwndViewGL);
    SetCapture(g_app.hwndViewGL);
    g_app.pendingLClick = isLeft;
    g_app.pendingRClick = !isLeft;
    g_app.downX = x;
    g_app.downY = y;
    g_app.lastX = x;
    g_app.lastY = y;
}

// -----------------------------------------------------------------------------
// Window Procedures
// -----------------------------------------------------------------------------

static LRESULT CALLBACK PanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            if (g_app.hwndInlineEdit) CloseInlinePxEditor(true);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintSidebar(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CTLCOLOREDIT: {
            if (reinterpret_cast<HWND>(lParam) == g_app.hwndInlineEdit) {
                HDC hdcEdit = reinterpret_cast<HDC>(wParam);
                SetTextColor(hdcEdit, RGB(198, 60, 8));
                SetBkColor(hdcEdit, RGB(255, 255, 255));
                return reinterpret_cast<LRESULT>(g_app.hInlineEditBg);
            }
            break;
        }
        case WM_COMMAND: {
            if (reinterpret_cast<HWND>(lParam) == g_app.hwndInlineEdit && HIWORD(wParam) == EN_KILLFOCUS) {
                CloseInlinePxEditor(true);
                return 0;
            }
            break;
        }
        case WM_MOUSEWHEEL: {
            HandlePanelMouseWheel(wParam);
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT) {
                if (g_app.hoverItem == UiItemId::EditOuterPx || g_app.hoverItem == UiItemId::EditInnerPx) {
                    SetCursor(LoadCursor(nullptr, IDC_IBEAM));
                } else {
                    bool interactive = (g_app.hoverItem != UiItemId::None || g_app.draggingSlider != UiItemId::None);
                    SetCursor(LoadCursor(nullptr, interactive ? IDC_HAND : IDC_ARROW));
                }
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
                UpdateSliderFromMouseX(g_app.draggingSlider, mx, false);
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
            if (hit == UiItemId::EditOuterPx || hit == UiItemId::EditInnerPx) {
                OpenInlinePxEditor(hit);
                return 0;
            }
            if (g_app.hwndInlineEdit) {
                CloseInlinePxEditor(true);
            }
            if (hit == UiItemId::SliderOuter || hit == UiItemId::SliderInner) {
                g_app.draggingSlider = hit;
                SetCapture(hwnd);
                UpdateSliderFromMouseX(hit, mx, false);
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
                UiItemId sl = g_app.draggingSlider;
                float mx = static_cast<float>(GET_X_LPARAM(lParam));
                g_app.draggingSlider = UiItemId::None;
                ReleaseCapture();
                UpdateSliderFromMouseX(sl, mx, true);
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

static void FillViewportBgSlice(Gdiplus::Graphics& g, HWND childHwnd, int w, int h) {
    const ViewportBgSpec& sp = GetViewportBgSpec(g_app.bgPreset);
    if (!sp.isGradient || !g_app.hwndViewGL || !childHwnd) {
        g.Clear(Gdiplus::Color(255, sp.topR, sp.topG, sp.topB));
        return;
    }
    RECT vRc = {}, cRc = {};
    if (!GetWindowRect(g_app.hwndViewGL, &vRc) || !GetWindowRect(childHwnd, &cRc)) {
        g.Clear(Gdiplus::Color(255, sp.topR, sp.topG, sp.topB));
        return;
    }
    const float viewH = std::max(2.0f, static_cast<float>(vRc.bottom - vRc.top));
    const float invHm1 = 1.0f / (viewH - 1.0f);
    const float t0 = std::clamp(static_cast<float>(cRc.top - vRc.top) * invHm1, 0.0f, 1.0f);
    const float t1 = std::clamp(static_cast<float>(cRc.bottom - vRc.top) * invHm1, 0.0f, 1.0f);
    auto lerpU8 = [](uint8_t a, uint8_t b, float t) -> uint8_t {
        return static_cast<uint8_t>(std::clamp<int>(
            static_cast<int>(std::lround(static_cast<float>(a) + static_cast<float>(b - a) * t)), 0, 255));
    };
    Gdiplus::Color colTop(255, lerpU8(sp.topR, sp.botR, t0), lerpU8(sp.topG, sp.botG, t0), lerpU8(sp.topB, sp.botB, t0));
    Gdiplus::Color colBot(255, lerpU8(sp.topR, sp.botR, t1), lerpU8(sp.topG, sp.botG, t1), lerpU8(sp.topB, sp.botB, t1));
    Gdiplus::LinearGradientBrush bgBr(
        Gdiplus::PointF(0.0f, 0.0f),
        Gdiplus::PointF(0.0f, static_cast<float>(h)),
        colTop, colBot);
    g.FillRectangle(&bgBr, -1, -1, w + 2, h + 2);
}

static UiRect GetBgBarSwatchRect(int idx, int barH) {
    const float sz = Sf(18.0f);
    const float gap = Sf(7.0f);
    const float startX = Sf(47.0f);
    const float sy = (static_cast<float>(barH) - sz) * 0.5f;
    return {startX + static_cast<float>(idx) * (sz + gap), sy, sz, sz};
}

static int HitTestBgBarSwatch(float mx, float my, int barH) {
    const float pad = Sf(3.0f);
    for (int i = 0; i < kViewportBgCount; ++i) {
        UiRect r = GetBgBarSwatchRect(i, barH);
        if (mx >= r.x - pad && mx <= r.x + r.w + pad &&
            my >= r.y - pad && my <= r.y + r.h + pad) {
            return i;
        }
    }
    return -1;
}

static void PaintBgBar(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = std::max(1, static_cast<int>(rc.right - rc.left));
    const int h = std::max(1, static_cast<int>(rc.bottom - rc.top));

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        // Pre-fill with the exact viewport background gradient slice at this Y position, and inset the
        // drawn pill concentrically by 3px so the 1-bit window region NEVER touches or clips the AA border!
        FillViewportBgSlice(g, hwnd, w, h);

        const float inset = 3.0f;
        UiRect pillRc = {inset, inset, static_cast<float>(w) - inset * 2.0f, static_cast<float>(h) - inset * 2.0f};
        const float pillRad = pillRc.h * 0.5f;
        FillRoundRect(g, pillRc, pillRad, kColCardBg);
        DrawRoundRectBorder(g, pillRc, pillRad, kColCardBorder, Sf(1.15f));

        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::Font fLbl(&ff, Sf(11.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fVal(&ff, Sf(11.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        Gdiplus::StringFormat sfL;
        sfL.SetAlignment(Gdiplus::StringAlignmentNear);
        sfL.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        Gdiplus::SolidBrush secBr(kColSection);
        g.DrawString(L"背景", -1, &fLbl,
                     Gdiplus::RectF(Sf(15.0f), 0.0f, Sf(32.0f), static_cast<float>(h)),
                     &sfL, &secBr);

        const int activeIdx = static_cast<int>(g_app.bgPreset);
        for (int i = 0; i < kViewportBgCount; ++i) {
            const ViewportBgSpec& sp = kViewportBgSpecs[i];
            const UiRect r = GetBgBarSwatchRect(i, h);
            const bool isAct = (i == activeIdx);
            const bool isHov = (i == g_app.bgBarHoverIdx);

            // Outer selection / hover halo ring
            if (isAct || isHov) {
                Gdiplus::Pen ringPen(isAct ? kColOrange : Gdiplus::Color(185, 242, 92, 25),
                                     isAct ? Sf(2.1f) : Sf(1.5f));
                const float pad = Sf(2.2f);
                g.DrawEllipse(&ringPen, r.x - pad, r.y - pad, r.w + pad * 2.0f, r.h + pad * 2.0f);
            }

            // Fill swatch circle with its true top->bottom gradient
            Gdiplus::LinearGradientBrush swBr(
                Gdiplus::PointF(r.x, r.y),
                Gdiplus::PointF(r.x, r.y + r.h),
                Gdiplus::Color(255, sp.topR, sp.topG, sp.topB),
                Gdiplus::Color(255, sp.botR, sp.botG, sp.botB));
            g.FillEllipse(&swBr, r.x, r.y, r.w, r.h);

            // Subtle crisp rim so the pure-white swatch stands out cleanly on the cream pill
            Gdiplus::Pen rimPen(Gdiplus::Color(165, 148, 130, 114), Sf(1.0f));
            g.DrawEllipse(&rimPen, r.x, r.y, r.w, r.h);
        }

        // Subtle vertical divider + hovered/active background preset name
        const float divX = Sf(47.0f) + static_cast<float>(kViewportBgCount) * Sf(25.0f) + Sf(2.0f);
        Gdiplus::Pen divPen(kColDivider, Sf(1.0f));
        g.DrawLine(&divPen, divX, Sf(10.0f), divX, static_cast<float>(h) - Sf(10.0f));

        const int showIdx = (g_app.bgBarHoverIdx >= 0 && g_app.bgBarHoverIdx < kViewportBgCount)
                                ? g_app.bgBarHoverIdx
                                : activeIdx;
        Gdiplus::SolidBrush valBr((g_app.bgBarHoverIdx >= 0) ? kColOrangeText : kColDark);
        g.DrawString(kViewportBgSpecs[showIdx].label, -1, &fVal,
                     Gdiplus::RectF(divX + Sf(8.0f), 0.0f,
                                    static_cast<float>(w) - divX - Sf(16.0f), static_cast<float>(h)),
                     &sfL, &valBr);
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static LRESULT CALLBACK BgBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintBgBar(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, g_app.bgBarHoverIdx >= 0 ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            if (!g_app.bgBarTracking) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                g_app.bgBarTracking = true;
            }
            RECT rc;
            GetClientRect(hwnd, &rc);
            int h = static_cast<int>(rc.bottom - rc.top);
            int hit = HitTestBgBarSwatch(static_cast<float>(GET_X_LPARAM(lParam)),
                                         static_cast<float>(GET_Y_LPARAM(lParam)), h);
            if (hit != g_app.bgBarHoverIdx) {
                g_app.bgBarHoverIdx = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            g_app.bgBarTracking = false;
            if (g_app.bgBarHoverIdx != -1) {
                g_app.bgBarHoverIdx = -1;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            if (g_app.isLoading.load()) return 0;
            if (g_app.hwndInlineEdit) CloseInlinePxEditor(true);
            RECT rc;
            GetClientRect(hwnd, &rc);
            int h = static_cast<int>(rc.bottom - rc.top);
            int hit = HitTestBgBarSwatch(static_cast<float>(GET_X_LPARAM(lParam)),
                                         static_cast<float>(GET_Y_LPARAM(lParam)), h);
            if (hit >= 0 && hit < kViewportBgCount) {
                SetViewportBgPreset(static_cast<ViewportBgPreset>(hit), true);
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void SchedulePartsVisibilityApply(bool refitCamera, const std::wstring& historyLabel = L"");

// -----------------------------------------------------------------------------
// Near-Part Floating Quick-Action Mini-Toolbar (隱藏 / 獨顯 / 半透明 / 尺寸模式)
// -----------------------------------------------------------------------------

static void ComputeQuickBarLayout(int w, int h) {
    auto& Q = g_app.quickLayout;
    const float pad = Sf(5.0f);
    const float gap = Sf(5.0f);
    const float bh = static_cast<float>(h) - pad * 2.0f;
    float x = pad;
    Q.btnHide    = {x, pad, Sf(64.0f), bh}; x += Q.btnHide.w + gap;
    Q.btnIsolate = {x, pad, Sf(64.0f), bh}; x += Q.btnIsolate.w + gap;
    Q.btnTrans   = {x, pad, Sf(78.0f), bh}; x += Q.btnTrans.w + gap;
    Q.btnMeasure = {x, pad, static_cast<float>(w) - x - pad, bh};
}

static QuickBarBtnId HitTestQuickBar(float mx, float my) {
    const auto& Q = g_app.quickLayout;
    if (Q.btnHide.Contains(mx, my)) return QuickBarBtnId::Hide;
    if (Q.btnIsolate.Contains(mx, my)) return QuickBarBtnId::Isolate;
    if (Q.btnTrans.Contains(mx, my)) return QuickBarBtnId::ToggleTrans;
    if (Q.btnMeasure.Contains(mx, my)) return QuickBarBtnId::Measure;
    return QuickBarBtnId::None;
}

static void HideQuickBar() {
    g_app.quickBarVisible = false;
    g_app.quickHover = QuickBarBtnId::None;
    if (g_app.hwndQuickBar && IsWindowVisible(g_app.hwndQuickBar)) {
        ShowWindow(g_app.hwndQuickBar, SW_HIDE);
    }
}

static void PositionQuickBar() {
    if (!g_app.hwndQuickBar || !g_app.hwndViewGL || !g_app.hwndMain || !g_app.quickBarVisible || g_app.measureMode) {
        if (g_app.hwndQuickBar && IsWindowVisible(g_app.hwndQuickBar)) {
            ShowWindow(g_app.hwndQuickBar, SW_HIDE);
        }
        return;
    }
    RECT vRc;
    GetWindowRect(g_app.hwndViewGL, &vRc);
    POINT vTopLeft = {vRc.left, vRc.top};
    ScreenToClient(g_app.hwndMain, &vTopLeft);
    const int viewW = static_cast<int>(vRc.right - vRc.left);
    const int viewH = static_cast<int>(vRc.bottom - vRc.top);

    const int qbW = Si(326.0f);
    const int qbH = Si(38.0f);
    if (viewW < qbW + Si(20.0f) || viewH < qbH + Si(64.0f)) {
        ShowWindow(g_app.hwndQuickBar, SW_HIDE);
        return;
    }

    // Smartly offset slightly above-right of clicked point (Creo Mini-Toolbar feel)
    int relX = g_app.quickBarAnchorX + Si(14.0f);
    int relY = g_app.quickBarAnchorY - qbH - Si(14.0f);
    if (relX + qbW > viewW - Si(12.0f)) relX = g_app.quickBarAnchorX - qbW - Si(14.0f);
    if (relY < Si(54.0f)) relY = g_app.quickBarAnchorY + Si(18.0f); // Avoid colliding with top-left BgBar
    relX = std::clamp(relX, Si(12.0f), std::max(Si(12.0f), viewW - qbW - Si(12.0f)));
    relY = std::clamp(relY, Si(54.0f), std::max(Si(54.0f), viewH - qbH - Si(12.0f)));

    MoveWindow(g_app.hwndQuickBar, vTopLeft.x + relX, vTopLeft.y + relY, qbW, qbH, TRUE);
    HRGN rgn = CreateRoundRectRgn(0, 0, qbW + 1, qbH + 1, qbH, qbH);
    SetWindowRgn(g_app.hwndQuickBar, rgn, TRUE);
    SetWindowPos(g_app.hwndQuickBar, HWND_TOP, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOACTIVATE);
    InvalidateRect(g_app.hwndQuickBar, nullptr, FALSE);
}

static void ShowQuickBarAtViewportPoint(int viewX, int viewY) {
    if (g_app.measureMode || g_app.selectedParts.empty()) {
        HideQuickBar();
        return;
    }
    g_app.quickBarAnchorX = viewX;
    g_app.quickBarAnchorY = viewY;
    g_app.quickBarVisible = true;
    g_app.quickHover = QuickBarBtnId::None;
    PositionQuickBar();
}

static void PaintQuickBar(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = std::max(1, static_cast<int>(rc.right - rc.left));
    const int h = std::max(1, static_cast<int>(rc.bottom - rc.top));
    ComputeQuickBarLayout(w, h);

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
        g.Clear(kColCardBg);

        UiRect bdRc = {0.75f, 0.75f, static_cast<float>(w) - 1.5f, static_cast<float>(h) - 1.5f};
        DrawRoundRectBorder(g, bdRc, (static_cast<float>(h) - 1.5f) * 0.5f, kColOrange, Sf(1.4f));

        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::Font fBtn(&ff, Sf(11.6f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::StringFormat sf;
        sf.SetAlignment(Gdiplus::StringAlignmentNear);
        sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        auto drawQuickBtn = [&](const UiRect& r, QuickBarBtnId id, ThemedMenuIcon ic, const wchar_t* txt, bool primary, bool active = false) {
            const bool hov = (g_app.quickHover == id);
            Gdiplus::Color bg = primary
                                    ? (hov ? kColOrangeHover : kColOrange)
                                    : (active ? kColDark : (hov ? kColOrangeSoft : kColSidebarBg));
            Gdiplus::Color bd = primary ? kColOrange : (active ? kColDark : (hov ? kColOrange : kColCardBorder));
            Gdiplus::Color tc = (primary || active) ? kColWhite : (hov ? kColOrangeText : kColDark);
            Gdiplus::Color icCol = (primary || active) ? kColWhite : (hov ? kColOrange : kColSection);

            FillRoundRect(g, r, r.h * 0.5f, bg);
            if (!primary && !active) {
                DrawRoundRectBorder(g, r, r.h * 0.5f, bd, Sf(1.1f));
            }
            DrawThemedMenuIcon(g, ic, r.x + Sf(14.0f), r.y + r.h * 0.5f, Sf(11.6f), icCol);
            Gdiplus::SolidBrush txBr(tc);
            g.DrawString(txt, -1, &fBtn,
                         Gdiplus::RectF(r.x + Sf(24.5f), r.y, r.w - Sf(27.0f), r.h),
                         &sf, &txBr);
        };

        const bool allTrans = !g_app.selectedParts.empty() &&
                              CountTransparentPartsIn(g_app.selectedParts) == static_cast<int>(g_app.selectedParts.size());
        const auto& Q = g_app.quickLayout;
        drawQuickBtn(Q.btnHide,    QuickBarBtnId::Hide,        ThemedMenuIcon::Hide,        L"隱藏",     false);
        drawQuickBtn(Q.btnIsolate, QuickBarBtnId::Isolate,     ThemedMenuIcon::Isolate,     L"獨顯",     false);
        drawQuickBtn(Q.btnTrans,   QuickBarBtnId::ToggleTrans, ThemedMenuIcon::Transparent, allTrans ? L"不透明" : L"半透明", false, allTrans);
        drawQuickBtn(Q.btnMeasure, QuickBarBtnId::Measure,     ThemedMenuIcon::Measure,     L"尺寸模式", true);
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static LRESULT CALLBACK QuickBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintQuickBar(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, g_app.quickHover != QuickBarBtnId::None ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        case WM_MOUSEMOVE: {
            if (!g_app.quickTracking) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                g_app.quickTracking = true;
            }
            QuickBarBtnId hit = HitTestQuickBar(static_cast<float>(GET_X_LPARAM(lParam)),
                                                static_cast<float>(GET_Y_LPARAM(lParam)));
            if (hit != g_app.quickHover) {
                g_app.quickHover = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            g_app.quickTracking = false;
            if (g_app.quickHover != QuickBarBtnId::None) {
                g_app.quickHover = QuickBarBtnId::None;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            if (g_app.isLoading.load() || g_app.selectedParts.empty()) return 0;
            QuickBarBtnId hit = HitTestQuickBar(static_cast<float>(GET_X_LPARAM(lParam)),
                                                static_cast<float>(GET_Y_LPARAM(lParam)));
            if (hit == QuickBarBtnId::Hide) {
                HideQuickBar();
                const int n = static_cast<int>(g_app.parts.size());
                for (int idx : g_app.selectedParts) {
                    if (idx >= 0 && idx < n) {
                        g_app.parts[static_cast<size_t>(idx)].visible = false;
                    }
                }
                RepaintTopBarNow();
                RepaintPartsPanelNow();
                SchedulePartsVisibilityApply(false, L"隱藏零件");
            } else if (hit == QuickBarBtnId::Isolate) {
                HideQuickBar();
                for (int i = 0; i < static_cast<int>(g_app.parts.size()); ++i) {
                    g_app.parts[static_cast<size_t>(i)].visible = IsPartSelected(i);
                }
                RepaintTopBarNow();
                RepaintPartsPanelNow();
                SchedulePartsVisibilityApply(true, L"獨顯零件");
            } else if (hit == QuickBarBtnId::ToggleTrans) {
                HideQuickBar();
                TogglePartsTransparency(g_app.selectedParts);
            } else if (hit == QuickBarBtnId::Measure) {
                std::vector<int> targets = g_app.selectedParts;
                EnterMeasureMode(targets);
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// -----------------------------------------------------------------------------
// Top Creo-Style Measure Toolbar (距離 / 半徑 / 長度 / 角度 / 外觀立方體 / 退出)
// -----------------------------------------------------------------------------

static void ComputeMeasureBarLayout(int w, int h) {
    auto& M = g_app.measureLayout;
    const float bh = Sf(28.0f);
    const float by = (static_cast<float>(h) - bh) * 0.5f;
    const float gap = Sf(6.0f);
    float x = Sf(12.0f);

    M.badgeTitle  = {x, by, Sf(82.0f), bh}; x += M.badgeTitle.w + Sf(10.0f);
    M.btnDistance = {x, by, Sf(64.0f), bh}; x += M.btnDistance.w + gap;
    M.btnRadius   = {x, by, Sf(78.0f), bh}; x += M.btnRadius.w + gap;
    M.btnLength   = {x, by, Sf(64.0f), bh}; x += M.btnLength.w + gap;
    M.btnAngle    = {x, by, Sf(64.0f), bh}; x += M.btnAngle.w + Sf(14.0f);
    M.btnBBox     = {x, by, Sf(96.0f), bh}; x += M.btnBBox.w + Sf(10.0f);
    M.btnClear    = {x, by, Sf(56.0f), bh};

    const float exitW = Sf(114.0f);
    M.btnExit = {static_cast<float>(w) - Sf(12.0f) - exitW, by, exitW, bh};
}

static MeasureBarBtnId HitTestMeasureBar(float mx, float my) {
    const auto& M = g_app.measureLayout;
    const float rightLimit = M.btnExit.x - Sf(6.0f);
    if (M.btnExit.Contains(mx, my)) return MeasureBarBtnId::ExitMeasure;
    if (M.btnDistance.Contains(mx, my) && M.btnDistance.x + M.btnDistance.w < rightLimit) return MeasureBarBtnId::ToolDistance;
    if (M.btnRadius.Contains(mx, my) && M.btnRadius.x + M.btnRadius.w < rightLimit) return MeasureBarBtnId::ToolRadius;
    if (M.btnLength.Contains(mx, my) && M.btnLength.x + M.btnLength.w < rightLimit) return MeasureBarBtnId::ToolLength;
    if (M.btnAngle.Contains(mx, my) && M.btnAngle.x + M.btnAngle.w < rightLimit) return MeasureBarBtnId::ToolAngle;
    if (M.btnBBox.Contains(mx, my) && M.btnBBox.x + M.btnBBox.w < rightLimit) return MeasureBarBtnId::ToggleBBox;
    if (M.btnClear.Contains(mx, my) && M.btnClear.x + M.btnClear.w < rightLimit) return MeasureBarBtnId::ClearMeasure;
    return MeasureBarBtnId::None;
}

static void PaintMeasureBar(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = std::max(1, static_cast<int>(rc.right - rc.left));
    const int h = std::max(1, static_cast<int>(rc.bottom - rc.top));
    ComputeMeasureBarLayout(w, h);

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        // Warm peach-tinted toolbar surface clearly linked to the app's Orange + Cream palette
        Gdiplus::SolidBrush bgBr(Gdiplus::Color(255, 248, 236, 222));
        g.FillRectangle(&bgBr, 0, 0, w, h);
        Gdiplus::Pen botPen(kColCardBorder, 1.0f);
        g.DrawLine(&botPen, 0.0f, static_cast<float>(h - 1), static_cast<float>(w), static_cast<float>(h - 1));

        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::Font fBtn(&ff, Sf(11.8f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBadge(&ff, Sf(11.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        const auto& M = g_app.measureLayout;
        const float rightLimit = M.btnExit.x - Sf(6.0f);

        // Orange Measure Mode title pill
        FillRoundRect(g, M.badgeTitle, M.badgeTitle.h * 0.5f, kColOrange);
        DrawThemedMenuIcon(g, ThemedMenuIcon::Measure,
                           M.badgeTitle.x + Sf(14.0f), M.badgeTitle.y + M.badgeTitle.h * 0.5f,
                           Sf(11.5f), kColWhite);
        Gdiplus::StringFormat sfC;
        sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
        sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sfC.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        Gdiplus::SolidBrush whiteBr(kColWhite);
        g.DrawString(L"尺寸模式", -1, &fBadge,
                     Gdiplus::RectF(M.badgeTitle.x + Sf(20.0f), M.badgeTitle.y, M.badgeTitle.w - Sf(24.0f), M.badgeTitle.h),
                     &sfC, &whiteBr);

        auto drawToolPill = [&](const UiRect& r, MeasureBarBtnId id, bool active, const wchar_t* txt) {
            if (r.x + r.w > rightLimit) return;
            const bool hov = (g_app.measureHover == id);
            Gdiplus::Color bg = active ? kColDark : (hov ? kColOrangeSoft : kColCardBg);
            Gdiplus::Color bd = active ? kColDark : (hov ? kColOrange : kColCardBorder);
            Gdiplus::Color tc = active ? kColWhite : (hov ? kColOrangeText : kColDark);
            DrawPillButton(g, r, txt, fBtn, bg, bd, tc, !active);
        };

        drawToolPill(M.btnDistance, MeasureBarBtnId::ToolDistance, g_app.measureTool == MeasureTool::Distance, L"距離");
        drawToolPill(M.btnRadius,   MeasureBarBtnId::ToolRadius,   g_app.measureTool == MeasureTool::Radius,   L"半徑 / Ø");
        drawToolPill(M.btnLength,   MeasureBarBtnId::ToolLength,   g_app.measureTool == MeasureTool::Length,   L"長度");
        drawToolPill(M.btnAngle,    MeasureBarBtnId::ToolAngle,    g_app.measureTool == MeasureTool::Angle,    L"角度");

        // Divider + Bounding Envelope (外包尺寸) toggle pill
        Gdiplus::Pen divPen(kColDivider, 1.0f);
        if (M.btnBBox.x + M.btnBBox.w < rightLimit) {
            float sepX = M.btnAngle.x + M.btnAngle.w + Sf(7.0f);
            g.DrawLine(&divPen, sepX, Sf(9.0f), sepX, static_cast<float>(h) - Sf(9.0f));

            const bool on = g_app.measureShowBBox;
            const bool hov = (g_app.measureHover == MeasureBarBtnId::ToggleBBox);
            Gdiplus::Color bg = on ? kColOrange : (hov ? kColOrangeSoft : kColCardBg);
            Gdiplus::Color bd = (on || hov) ? kColOrange : kColCardBorder;
            Gdiplus::Color tc = on ? kColWhite : (hov ? kColOrangeText : kColDark);
            FillRoundRect(g, M.btnBBox, M.btnBBox.h * 0.5f, bg);
            if (!on) DrawRoundRectBorder(g, M.btnBBox, M.btnBBox.h * 0.5f, bd, Sf(1.2f));
            const float dotD = Sf(6.5f);
            Gdiplus::SolidBrush dotBr(on ? kColWhite : kColToggleOff);
            g.FillEllipse(&dotBr, M.btnBBox.x + Sf(11.0f), M.btnBBox.y + (M.btnBBox.h - dotD) * 0.5f, dotD, dotD);
            Gdiplus::SolidBrush txBr(tc);
            g.DrawString(L"整體尺寸", -1, &fBtn,
                         Gdiplus::RectF(M.btnBBox.x + Sf(20.0f), M.btnBBox.y, M.btnBBox.w - Sf(26.0f), M.btnBBox.h),
                         &sfC, &txBr);
        }

        if (M.btnClear.x + M.btnClear.w < rightLimit) {
            const bool hov = (g_app.measureHover == MeasureBarBtnId::ClearMeasure);
            DrawPillButton(g, M.btnClear, L"清除", fBtn,
                           hov ? kColOrangeSoft : kColCardBg,
                           hov ? kColOrange : kColCardBorder,
                           hov ? kColOrangeText : kColSection, true);
        }

        // Right-aligned Exit Measure Mode pill
        const bool eHov = (g_app.measureHover == MeasureBarBtnId::ExitMeasure);
        DrawPillButton(g, M.btnExit, L"退出尺寸模式", fBtn,
                       eHov ? kColOrange : kColDark,
                       eHov ? kColOrange : kColDark,
                       kColWhite, false);
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static LRESULT CALLBACK MeasureBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintMeasureBar(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, g_app.measureHover != MeasureBarBtnId::None ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        case WM_MOUSEMOVE: {
            if (!g_app.measureTracking) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                g_app.measureTracking = true;
            }
            MeasureBarBtnId hit = HitTestMeasureBar(static_cast<float>(GET_X_LPARAM(lParam)),
                                                    static_cast<float>(GET_Y_LPARAM(lParam)));
            if (hit != g_app.measureHover) {
                g_app.measureHover = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            g_app.measureTracking = false;
            if (g_app.measureHover != MeasureBarBtnId::None) {
                g_app.measureHover = MeasureBarBtnId::None;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            MeasureBarBtnId hit = HitTestMeasureBar(static_cast<float>(GET_X_LPARAM(lParam)),
                                                    static_cast<float>(GET_Y_LPARAM(lParam)));
            switch (hit) {
                case MeasureBarBtnId::ToolDistance: SetMeasureTool(MeasureTool::Distance); break;
                case MeasureBarBtnId::ToolRadius:   SetMeasureTool(MeasureTool::Radius); break;
                case MeasureBarBtnId::ToolLength:   SetMeasureTool(MeasureTool::Length); break;
                case MeasureBarBtnId::ToolAngle:    SetMeasureTool(MeasureTool::Angle); break;
                case MeasureBarBtnId::ToggleBBox:   ToggleMeasureBBox(); break;
                case MeasureBarBtnId::ClearMeasure: ClearMeasureEntities(true); break;
                case MeasureBarBtnId::ExitMeasure:  ExitMeasureMode(true); break;
                default: break;
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// -----------------------------------------------------------------------------
// Floating Bottom-Left Measurement Result & Max-Envelope Readout Card
// -----------------------------------------------------------------------------

static UiRect GetMeasureCardCopyRect(int w, int h) {
    const float bw = Sf(78.0f);
    const float bh = Sf(26.0f);
    return {static_cast<float>(w) - Sf(12.0f) - bw, Sf(10.0f), bw, bh};
}

static void PaintMeasureCard(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = std::max(1, static_cast<int>(rc.right - rc.left));
    const int h = std::max(1, static_cast<int>(rc.bottom - rc.top));

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        FillViewportBgSlice(g, hwnd, w, h);

        const float inset = 2.5f;
        const float rad = Sf(13.0f);
        UiRect cardRc = {inset, inset, static_cast<float>(w) - inset * 2.0f, static_cast<float>(h) - inset * 2.0f};
        FillRoundRect(g, cardRc, rad, kColCardBg);
        DrawRoundRectBorder(g, cardRc, rad, kColCardBorder, Sf(1.2f));

        // Left vertical signature orange accent bar
        UiRect accentBar = {Sf(10.0f), Sf(12.0f), Sf(4.0f), static_cast<float>(h) - Sf(24.0f)};
        FillRoundRect(g, accentBar, Sf(2.0f), kColOrange);

        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::Font fMain(&ff, Sf(13.5f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fSub(&ff, Sf(11.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBtn(&ff, Sf(11.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        Gdiplus::StringFormat sfL;
        sfL.SetAlignment(Gdiplus::StringAlignmentNear);
        sfL.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sfL.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        sfL.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

        const UiRect copyRc = GetMeasureCardCopyRect(w, h);
        const float textW = g_app.measureCopyText.empty()
                                ? (static_cast<float>(w) - Sf(34.0f))
                                : (copyRc.x - Sf(28.0f));

        Gdiplus::SolidBrush mainBr(kColOrangeText);
        g.DrawString(g_app.measureResultPrimary.c_str(), -1, &fMain,
                     Gdiplus::RectF(Sf(21.0f), Sf(9.0f), textW, Sf(22.0f)),
                     &sfL, &mainBr);

        Gdiplus::SolidBrush subBr(kColSection);
        g.DrawString(g_app.measureResultDetail.c_str(), -1, &fSub,
                     Gdiplus::RectF(Sf(21.0f), Sf(31.0f), static_cast<float>(w) - Sf(34.0f), Sf(18.0f)),
                     &sfL, &subBr);

        // Outer Bounding Envelope bar (L x W x H mm): shown ONLY when user enables 整體尺寸!
        if (g_app.measureShowBBox && g_app.measureHasBBox) {
            UiRect envRc = {Sf(21.0f), Sf(53.0f), static_cast<float>(w) - Sf(34.0f), Sf(22.0f)};
            FillRoundRect(g, envRc, Sf(6.0f), kColFooterBg);
            std::wostringstream envText;
            envText << L"整體尺寸 (L×W×H)：X " << FormatMm(g_app.measureBBoxDX)
                    << L"  ×  Y " << FormatMm(g_app.measureBBoxDY)
                    << L"  ×  Z " << FormatMm(g_app.measureBBoxDZ) << L" mm";
            Gdiplus::SolidBrush darkBr(kColDark);
            g.DrawString(envText.str().c_str(), -1, &fSub,
                         Gdiplus::RectF(envRc.x + Sf(8.0f), envRc.y, envRc.w - Sf(16.0f), envRc.h),
                         &sfL, &darkBr);
        }

        // Copy measurement value button
        if (!g_app.measureCopyText.empty()) {
            const bool hov = g_app.measureCardHoverCopy;
            Gdiplus::Color bg = g_app.measureCardCopiedFlash
                                    ? kColSuccess
                                    : (hov ? kColOrange : kColOrangeSoft);
            Gdiplus::Color tc = (g_app.measureCardCopiedFlash || hov) ? kColWhite : kColOrangeText;
            DrawPillButton(g, copyRc,
                           g_app.measureCardCopiedFlash ? L"已複製!" : L"複製數值",
                           fBtn, bg, kColOrange, tc, !g_app.measureCardCopiedFlash && !hov);
        }
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static LRESULT CALLBACK MeasureCardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintMeasureCard(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, g_app.measureCardHoverCopy ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        case WM_MOUSEMOVE: {
            if (!g_app.measureCardTracking) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                g_app.measureCardTracking = true;
            }
            RECT rc;
            GetClientRect(hwnd, &rc);
            UiRect copyRc = GetMeasureCardCopyRect(static_cast<int>(rc.right - rc.left),
                                                   static_cast<int>(rc.bottom - rc.top));
            bool hov = !g_app.measureCopyText.empty() &&
                       copyRc.Contains(static_cast<float>(GET_X_LPARAM(lParam)),
                                       static_cast<float>(GET_Y_LPARAM(lParam)));
            if (hov != g_app.measureCardHoverCopy) {
                g_app.measureCardHoverCopy = hov;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            g_app.measureCardTracking = false;
            if (g_app.measureCardHoverCopy) {
                g_app.measureCardHoverCopy = false;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            UiRect copyRc = GetMeasureCardCopyRect(static_cast<int>(rc.right - rc.left),
                                                   static_cast<int>(rc.bottom - rc.top));
            if (!g_app.measureCopyText.empty() &&
                copyRc.Contains(static_cast<float>(GET_X_LPARAM(lParam)),
                                static_cast<float>(GET_Y_LPARAM(lParam)))) {
                if (CopyTextToClipboard(g_app.hwndMain, g_app.measureCopyText)) {
                    g_app.measureCardCopiedFlash = true;
                    SetStatusBadge(false, L"已複製尺寸：" + g_app.measureCopyText, true);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// -----------------------------------------------------------------------------
// Dynamic Multi-Pane Window Layout (Sidebar | TopBar [+ MeasureBar] + 3D View | Parts)
// -----------------------------------------------------------------------------

static void LayoutMainChildWindows() {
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
    g_app.partsPanelWidth = Si(292.0f);

    const int leftW = g_app.panelWidth;
    const int topH = g_app.topBarHeight;
    const int measureH = g_app.measureMode ? g_app.measureBarHeight : 0;
    const int viewTop = topH + measureH;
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

static void SchedulePartsVisibilityApply(bool refitCamera, const std::wstring& historyLabel) {
    // 0ms instant O(K_changed) visibility update in Pure Viewer mode;
    // immediate live OpenGL feedback + 70ms debounced 2x silhouette in Line-Art mode!
    const bool debounceLineArt = (!refitCamera && g_app.lineArtMode);
    SyncPartsVisibilityFast(refitCamera, debounceLineArt, historyLabel);
}

// -----------------------------------------------------------------------------
// Top Viewport Toolbar: Undo/Redo + View Angles + Perspective (Left) | Tree & Copy (Right)
// -----------------------------------------------------------------------------

static void ComputeTopBarLayout(int w, int h) {
    auto& T = g_app.topLayout;
    const float bh = Sf(28.0f);
    const float by = (static_cast<float>(h) - bh) * 0.5f;
    const float gap = Sf(5.0f);
    float x = Sf(12.0f);

    // Compact Undo (Ctrl+Z) & Redo (Ctrl+Y) round buttons on far left
    const float histW = Sf(28.0f);
    T.btnUndo = {x, by, histW, bh}; x += histW + Sf(4.0f);
    T.btnRedo = {x, by, histW, bh}; x += histW + Sf(10.0f);

    T.btnFit = {x, by, Sf(76.0f), bh};
    x += T.btnFit.w + Sf(10.0f);

    const float vw = Sf(42.0f);
    T.btnIso   = {x, by, vw, bh}; x += vw + gap;
    T.btnFront = {x, by, vw, bh}; x += vw + gap;
    T.btnBack  = {x, by, vw, bh}; x += vw + gap;
    T.btnRight = {x, by, vw, bh}; x += vw + gap;
    T.btnLeft  = {x, by, vw, bh}; x += vw + gap;
    T.btnTop   = {x, by, vw, bh}; x += vw + Sf(10.0f);

    // Perspective projection pill right beside the 6 view angles
    T.btnPerspective = {x, by, Sf(60.0f), bh};
    x += T.btnPerspective.w + Sf(10.0f);

    // Whole-Assembly Measure Mode toggle pill right beside Perspective
    T.btnMeasure = {x, by, Sf(88.0f), bh};

    // Right-aligned action pills at the top-right corner of the app
    const float copyW = Sf(108.0f);
    const float partsW = Sf(114.0f);
    const float rx = static_cast<float>(w) - Sf(12.0f);

    T.btnCopyImage = {rx - copyW, by, copyW, bh};
    T.btnPartsToggle = {T.btnCopyImage.x - Sf(7.0f) - partsW, by, partsW, bh};
}

static TopBarItemId HitTestTopBar(float x, float y) {
    const auto& T = g_app.topLayout;
    const float rightLimit = T.btnPartsToggle.x - Sf(6.0f);
    if (T.btnCopyImage.Contains(x, y)) return TopBarItemId::BtnCopyImage;
    if (T.btnPartsToggle.Contains(x, y)) return TopBarItemId::BtnPartsToggle;
    if (T.btnUndo.Contains(x, y) && T.btnUndo.x + T.btnUndo.w < rightLimit) return TopBarItemId::BtnUndo;
    if (T.btnRedo.Contains(x, y) && T.btnRedo.x + T.btnRedo.w < rightLimit) return TopBarItemId::BtnRedo;
    if (T.btnFit.Contains(x, y) && T.btnFit.x + T.btnFit.w < rightLimit) return TopBarItemId::BtnFit;
    if (T.btnIso.Contains(x, y) && T.btnIso.x + T.btnIso.w < rightLimit) return TopBarItemId::BtnIso;
    if (T.btnFront.Contains(x, y) && T.btnFront.x + T.btnFront.w < rightLimit) return TopBarItemId::BtnFront;
    if (T.btnBack.Contains(x, y) && T.btnBack.x + T.btnBack.w < rightLimit) return TopBarItemId::BtnBack;
    if (T.btnRight.Contains(x, y) && T.btnRight.x + T.btnRight.w < rightLimit) return TopBarItemId::BtnRight;
    if (T.btnLeft.Contains(x, y) && T.btnLeft.x + T.btnLeft.w < rightLimit) return TopBarItemId::BtnLeft;
    if (T.btnTop.Contains(x, y) && T.btnTop.x + T.btnTop.w < rightLimit) return TopBarItemId::BtnTop;
    if (T.btnPerspective.Contains(x, y) && T.btnPerspective.x + T.btnPerspective.w < rightLimit) {
        return TopBarItemId::BtnPerspective;
    }
    if (T.btnMeasure.Contains(x, y) && T.btnMeasure.x + T.btnMeasure.w < rightLimit) {
        return TopBarItemId::BtnMeasure;
    }
    return TopBarItemId::None;
}

static void DrawUndoRedoIcon(Gdiplus::Graphics& g, const UiRect& rc, bool isRedo, const Gdiplus::Color& col) {
    const float cx = rc.x + rc.w * 0.5f;
    const float cy = rc.y + rc.h * 0.5f;
    const float dir = isRedo ? 1.0f : -1.0f;
    Gdiplus::Pen p(col, Sf(1.85f));
    p.SetStartCap(Gdiplus::LineCapRound);
    p.SetEndCap(Gdiplus::LineCapRound);
    p.SetLineJoin(Gdiplus::LineJoinRound);

    // Curved U-turn arrow
    Gdiplus::PointF stem[4] = {
        {cx - dir * Sf(4.6f), cy + Sf(3.6f)},
        {cx - dir * Sf(0.2f), cy + Sf(3.6f)},
        {cx + dir * Sf(4.0f), cy + Sf(1.0f)},
        {cx + dir * Sf(0.2f), cy - Sf(2.6f)}
    };
    g.DrawCurve(&p, stem, 4, 0.45f);
    g.DrawLine(&p, cx + dir * Sf(0.2f), cy - Sf(2.6f), cx - dir * Sf(4.2f), cy - Sf(2.6f));

    // Crisp arrowhead tip
    const float tipX = cx - dir * Sf(4.6f);
    const float tipY = cy - Sf(2.6f);
    Gdiplus::PointF head[3] = {
        {tipX + dir * Sf(3.2f), tipY - Sf(2.8f)},
        {tipX,                  tipY},
        {tipX + dir * Sf(3.2f), tipY + Sf(2.8f)}
    };
    g.DrawLines(&p, head, 3);
}

static void DrawCopyIcon(Gdiplus::Graphics& g, float x, float y, float s, const Gdiplus::Color& col) {
    Gdiplus::Pen p(col, Sf(1.6f));
    p.SetLineJoin(Gdiplus::LineJoinRound);
    // Back sheet
    Gdiplus::GraphicsPath back;
    AddRoundRect(back, x + s * 0.28f, y, s * 0.66f, s * 0.72f, Sf(2.0f));
    g.DrawPath(&p, &back);
    // Front sheet
    Gdiplus::GraphicsPath front;
    AddRoundRect(front, x, y + s * 0.28f, s * 0.66f, s * 0.72f, Sf(2.0f));
    g.DrawPath(&p, &front);
}

static void PaintTopBar(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = std::max(1, static_cast<int>(rc.right - rc.left));
    int h = std::max(1, static_cast<int>(rc.bottom - rc.top));
    ComputeTopBarLayout(w, h);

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
        g.DrawLine(&divPen, 0.0f, static_cast<float>(h - 1), static_cast<float>(w), static_cast<float>(h - 1));

        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::Font fBtn(&ff, Sf(12.0f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBtnSm(&ff, Sf(11.6f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        const auto& T = g_app.topLayout;
        const float rightLimit = T.btnPartsToggle.x - Sf(6.0f);
        auto isHov = [](TopBarItemId id) { return g_app.topHover == id || g_app.topPressed == id; };

        // Undo & Redo circular icon buttons (Ctrl+Z / Ctrl+Y)
        auto drawHistBtn = [&](const UiRect& r, TopBarItemId id, bool enabled, bool isRedo) {
            if (r.x + r.w > rightLimit) return;
            bool hov = enabled && isHov(id);
            Gdiplus::Color bg = hov ? kColOrangeSoft : kColCardBg;
            Gdiplus::Color bd = hov ? kColOrange : kColCardBorder;
            Gdiplus::Color ic = !enabled ? kColToggleOff : (hov ? kColOrangeText : kColDark);
            FillRoundRect(g, r, r.h * 0.5f, bg);
            DrawRoundRectBorder(g, r, r.h * 0.5f, bd, Sf(1.2f));
            DrawUndoRedoIcon(g, r, isRedo, ic);
        };
        drawHistBtn(T.btnUndo, TopBarItemId::BtnUndo, CanUndo(), false);
        drawHistBtn(T.btnRedo, TopBarItemId::BtnRedo, CanRedo(), true);

        if (T.btnFit.x + T.btnFit.w < rightLimit) {
            float sep0X = T.btnRedo.x + T.btnRedo.w + Sf(5.0f);
            g.DrawLine(&divPen, sep0X, Sf(11.0f), sep0X, static_cast<float>(h) - Sf(11.0f));

            // Fit / Center button
            DrawPillButton(g, T.btnFit, L"置中 (F)", fBtn,
                           isHov(TopBarItemId::BtnFit) ? kColOrangeSoft : kColCardBg,
                           isHov(TopBarItemId::BtnFit) ? kColOrange : kColCardBorder,
                           isHov(TopBarItemId::BtnFit) ? kColOrangeText : kColDark, true);
        }

        // Subtle vertical separator 1
        if (T.btnIso.x + T.btnIso.w < rightLimit) {
            float sep1X = T.btnFit.x + T.btnFit.w + Sf(5.0f);
            g.DrawLine(&divPen, sep1X, Sf(11.0f), sep1X, static_cast<float>(h) - Sf(11.0f));
        }

        // 6 Creo-aligned Standard View pills (+Y Up, +Z Front, +X Right)
        auto drawView = [&](const UiRect& r, TopBarItemId id, const std::wstring& txt) {
            if (r.x + r.w > rightLimit) return;
            bool hov = isHov(id);
            DrawPillButton(g, r, txt, fBtnSm,
                           hov ? kColOrange : kColCardBg,
                           hov ? kColOrange : kColCardBorder,
                           hov ? kColWhite : kColDark, !hov);
        };
        drawView(T.btnIso,   TopBarItemId::BtnIso,   L"等角");
        drawView(T.btnFront, TopBarItemId::BtnFront, L"前視");
        drawView(T.btnBack,  TopBarItemId::BtnBack,  L"後視");
        drawView(T.btnRight, TopBarItemId::BtnRight, L"右視");
        drawView(T.btnLeft,  TopBarItemId::BtnLeft,  L"左視");
        drawView(T.btnTop,   TopBarItemId::BtnTop,   L"俯視");

        // Helper for status-dot toggle pill (Perspective)
        auto drawDotTogglePill = [&](const UiRect& r, TopBarItemId id, bool on, const wchar_t* txt) {
            if (r.x + r.w > rightLimit) return;
            bool hov = isHov(id);
            Gdiplus::Color bg = on ? kColOrange : (hov ? kColOrangeSoft : kColCardBg);
            Gdiplus::Color bd = (on || hov) ? kColOrange : kColCardBorder;
            Gdiplus::Color tc = on ? kColWhite : (hov ? kColOrangeText : kColDark);
            FillRoundRect(g, r, r.h * 0.5f, bg);
            if (!on) {
                DrawRoundRectBorder(g, r, r.h * 0.5f, bd, Sf(1.2f));
            }
            const float dotD = Sf(6.5f);
            Gdiplus::SolidBrush dotBr(on ? kColWhite : kColToggleOff);
            g.FillEllipse(&dotBr, r.x + Sf(9.5f), r.y + (r.h - dotD) * 0.5f, dotD, dotD);
            Gdiplus::StringFormat sfTog;
            sfTog.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfTog.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush txBr(tc);
            g.DrawString(txt, -1, &fBtnSm,
                         Gdiplus::RectF(r.x + Sf(14.0f), r.y, r.w - Sf(18.0f), r.h),
                         &sfTog, &txBr);
        };

        // Subtle vertical separator 2 + Perspective pill
        if (T.btnPerspective.x + T.btnPerspective.w < rightLimit) {
            float sep2X = T.btnTop.x + T.btnTop.w + Sf(5.0f);
            g.DrawLine(&divPen, sep2X, Sf(11.0f), sep2X, static_cast<float>(h) - Sf(11.0f));
            drawDotTogglePill(T.btnPerspective, TopBarItemId::BtnPerspective, g_app.usePerspective, L"透視");
        }

        // Subtle vertical separator 3 + Whole-Assembly Measure Mode toggle pill
        if (T.btnMeasure.x + T.btnMeasure.w < rightLimit) {
            float sep3X = T.btnPerspective.x + T.btnPerspective.w + Sf(5.0f);
            g.DrawLine(&divPen, sep3X, Sf(11.0f), sep3X, static_cast<float>(h) - Sf(11.0f));

            const bool mOn = g_app.measureMode;
            const bool mHov = isHov(TopBarItemId::BtnMeasure);
            Gdiplus::Color mBg = mOn ? kColOrange : (mHov ? kColOrangeSoft : kColCardBg);
            Gdiplus::Color mBd = (mOn || mHov) ? kColOrange : kColCardBorder;
            Gdiplus::Color mTc = mOn ? kColWhite : (mHov ? kColOrangeText : kColDark);
            Gdiplus::Color mIc = mOn ? kColWhite : (mHov ? kColOrange : kColSection);

            FillRoundRect(g, T.btnMeasure, T.btnMeasure.h * 0.5f, mBg);
            if (!mOn) {
                DrawRoundRectBorder(g, T.btnMeasure, T.btnMeasure.h * 0.5f, mBd, Sf(1.2f));
            }
            DrawThemedMenuIcon(g, ThemedMenuIcon::Measure,
                               T.btnMeasure.x + Sf(14.5f), T.btnMeasure.y + T.btnMeasure.h * 0.5f,
                               Sf(11.8f), mIc);
            Gdiplus::StringFormat sfMeas;
            sfMeas.SetAlignment(Gdiplus::StringAlignmentNear);
            sfMeas.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfMeas.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::SolidBrush mTxBr(mTc);
            g.DrawString(L"尺寸模式", -1, &fBtnSm,
                         Gdiplus::RectF(T.btnMeasure.x + Sf(25.0f), T.btnMeasure.y,
                                        T.btnMeasure.w - Sf(28.0f), T.btnMeasure.h),
                         &sfMeas, &mTxBr);
        }

        // Creo Model Tree drawer toggle pill
        const int totalP = static_cast<int>(g_app.parts.size());
        const int visP = CountVisibleParts();
        std::wostringstream pLbl;
        pLbl << L"模型樹 (";
        if (visP < totalP) pLbl << visP << L"/" << totalP;
        else pLbl << totalP;
        pLbl << L")";

        bool pOpen = g_app.showPartsPanel;
        bool pHov = isHov(TopBarItemId::BtnPartsToggle);
        Gdiplus::Color pBg = pOpen ? kColOrange : (pHov ? kColOrangeSoft : kColCardBg);
        Gdiplus::Color pBd = (pOpen || pHov) ? kColOrange : kColCardBorder;
        Gdiplus::Color pTc = pOpen ? kColWhite : (pHov ? kColOrangeText : kColDark);
        DrawPillButton(g, T.btnPartsToggle, pLbl.str(), fBtnSm, pBg, pBd, pTc, !pOpen);

        // Top-right Copy Image dropdown button (Current / Transparent PNG / Pure Line-Art)
        bool cHov = isHov(TopBarItemId::BtnCopyImage);
        Gdiplus::Color cBg = g_app.copyFeedbackActive ? kColSuccess : (cHov ? kColOrange : kColDark);
        FillRoundRect(g, T.btnCopyImage, T.btnCopyImage.h * 0.5f, cBg);

        const float iconSz = Sf(12.5f);
        const float iconX = T.btnCopyImage.x + Sf(10.0f);
        const float iconY = T.btnCopyImage.y + (T.btnCopyImage.h - iconSz) * 0.5f;
        if (g_app.copyFeedbackActive) {
            Gdiplus::Pen chkPen(kColWhite, Sf(2.0f));
            chkPen.SetStartCap(Gdiplus::LineCapRound);
            chkPen.SetEndCap(Gdiplus::LineCapRound);
            chkPen.SetLineJoin(Gdiplus::LineJoinRound);
            Gdiplus::PointF pts[3] = {
                {iconX + Sf(1.0f), iconY + iconSz * 0.55f},
                {iconX + iconSz * 0.42f, iconY + iconSz * 0.85f},
                {iconX + iconSz, iconY + iconSz * 0.18f}
            };
            g.DrawLines(&chkPen, pts, 3);
        } else {
            DrawCopyIcon(g, iconX, iconY, iconSz, kColWhite);
        }

        Gdiplus::StringFormat sf;
        sf.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush whiteBr(kColWhite);
        if (g_app.copyFeedbackActive) {
            g.DrawString(g_app.copyFeedbackLabel.c_str(), -1, &fBtnSm,
                         Gdiplus::RectF(T.btnCopyImage.x + Sf(23.0f), T.btnCopyImage.y,
                                        T.btnCopyImage.w - Sf(28.0f), T.btnCopyImage.h),
                         &sf, &whiteBr);
        } else {
            g.DrawString(L"複製圖片", -1, &fBtnSm,
                         Gdiplus::RectF(T.btnCopyImage.x + Sf(22.0f), T.btnCopyImage.y,
                                        T.btnCopyImage.w - Sf(38.0f), T.btnCopyImage.h),
                         &sf, &whiteBr);
            // Crisp downward dropdown chevron
            float cx = T.btnCopyImage.x + T.btnCopyImage.w - Sf(12.5f);
            float cy = T.btnCopyImage.y + T.btnCopyImage.h * 0.5f - Sf(1.0f);
            Gdiplus::Pen chevPen(kColWhite, Sf(1.7f));
            chevPen.SetStartCap(Gdiplus::LineCapRound);
            chevPen.SetEndCap(Gdiplus::LineCapRound);
            chevPen.SetLineJoin(Gdiplus::LineJoinRound);
            Gdiplus::PointF cPts[3] = {
                {cx - Sf(3.3f), cy - Sf(1.2f)},
                {cx, cy + Sf(2.3f)},
                {cx + Sf(3.3f), cy - Sf(1.2f)}
            };
            g.DrawLines(&chevPen, cPts, 3);
        }
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static void ExecuteTopBarClick(TopBarItemId id) {
    if (g_app.isLoading.load()) {
        SetStatusBadge(true, L"模型載入中，請稍候...", true);
        return;
    }
    HideQuickBar();
    SafeInvoke([&]() {
        switch (id) {
            case TopBarItemId::BtnUndo:
                UndoHistory();
                break;
            case TopBarItemId::BtnRedo:
                RedoHistory();
                break;
            case TopBarItemId::BtnFit:
                ResetAndFitView();
                break;
            case TopBarItemId::BtnIso:
                SetCreoView(CreoView::Iso);
                break;
            case TopBarItemId::BtnFront:
                SetCreoView(CreoView::Front);
                break;
            case TopBarItemId::BtnBack:
                SetCreoView(CreoView::Back);
                break;
            case TopBarItemId::BtnRight:
                SetCreoView(CreoView::Right);
                break;
            case TopBarItemId::BtnLeft:
                SetCreoView(CreoView::Left);
                break;
            case TopBarItemId::BtnTop:
                SetCreoView(CreoView::Top);
                break;
            case TopBarItemId::BtnPerspective:
                g_app.usePerspective = !g_app.usePerspective;
                RepaintTopBarNow();
                ApplyShapeAppearance(false, true);
                break;
            case TopBarItemId::BtnMeasure:
                if (g_app.measureMode) {
                    ExitMeasureMode(true);
                } else {
                    EnterMeasureMode({}, true);
                }
                break;
            case TopBarItemId::BtnPartsToggle:
                g_app.showPartsPanel = !g_app.showPartsPanel;
                LayoutMainChildWindows();
                RepaintTopBarNow();
                RepaintPartsPanelNow();
                break;
            case TopBarItemId::BtnCopyImage: {
                if (g_app.hwndInlineEdit) CloseInlinePxEditor(true);
                std::vector<ThemedMenuItem> items = {
                    {1, L"複製圖片（含目前背景）",     ThemedMenuIcon::CopyImg,  false},
                    {2, L"複製 PNG（去背）",           ThemedMenuIcon::CopyPng,  false},
                    {3, L"複製純線稿（無底色僅留黑線）", ThemedMenuIcon::CopyLine, false}
                };
                const auto& btn = g_app.topLayout.btnCopyImage;
                POINT pt = {
                    static_cast<LONG>(std::lround(btn.x + btn.w)),
                    static_cast<LONG>(std::lround(btn.y + btn.h + Sf(4.0f)))
                };
                ClientToScreen(g_app.hwndTopBar, &pt);
                UINT cmd = ShowThemedPopupMenu(g_app.hwndMain, pt, items, true);

                if (cmd == 1) {
                    CopyCurrentViewToClipboard(CopyMode::Current);
                } else if (cmd == 2) {
                    CopyCurrentViewToClipboard(CopyMode::TransparentPng);
                } else if (cmd == 3) {
                    CopyCurrentViewToClipboard(CopyMode::PureLineArt);
                }
                break;
            }
            default:
                break;
        }
    });
}

static LRESULT CALLBACK TopBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintTopBar(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, g_app.topHover != TopBarItemId::None ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            if (!g_app.trackingTopBar) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                g_app.trackingTopBar = true;
            }
            TopBarItemId hit = HitTestTopBar(static_cast<float>(GET_X_LPARAM(lParam)),
                                             static_cast<float>(GET_Y_LPARAM(lParam)));
            if (hit != g_app.topHover) {
                g_app.topHover = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            g_app.trackingTopBar = false;
            if (g_app.topHover != TopBarItemId::None) {
                g_app.topHover = TopBarItemId::None;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONDOWN: {
            TopBarItemId hit = HitTestTopBar(static_cast<float>(GET_X_LPARAM(lParam)),
                                             static_cast<float>(GET_Y_LPARAM(lParam)));
            if (hit != TopBarItemId::None) {
                g_app.topPressed = hit;
                SetCapture(hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            if (g_app.topPressed != TopBarItemId::None) {
                float mx = static_cast<float>(GET_X_LPARAM(lParam));
                float my = static_cast<float>(GET_Y_LPARAM(lParam));
                TopBarItemId clicked = g_app.topPressed;
                g_app.topPressed = TopBarItemId::None;
                ReleaseCapture();
                InvalidateRect(hwnd, nullptr, FALSE);
                if (HitTestTopBar(mx, my) == clicked) {
                    ExecuteTopBarClick(clicked);
                }
            }
            return 0;
        }
        case WM_CAPTURECHANGED: {
            g_app.topPressed = TopBarItemId::None;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// -----------------------------------------------------------------------------
// Collapsible Right-Side Creo-Style Hierarchical Model Tree Drawer
// -----------------------------------------------------------------------------

static WNDPROC s_origPartsSearchProc = nullptr;

static LRESULT CALLBACK PartsSearchEditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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
        LRESULT r = s_origPartsSearchProc ? CallWindowProcW(s_origPartsSearchProc, hwnd, msg, wParam, lParam)
                                          : DefWindowProcW(hwnd, msg, wParam, lParam);
        if (g_app.hwndPartsPanel) InvalidateRect(g_app.hwndPartsPanel, nullptr, FALSE);
        InvalidateRect(hwnd, nullptr, FALSE);
        return r;
    } else if (msg == WM_PAINT) {
        LRESULT r = s_origPartsSearchProc ? CallWindowProcW(s_origPartsSearchProc, hwnd, msg, wParam, lParam)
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
    if (s_origPartsSearchProc) {
        return CallWindowProcW(s_origPartsSearchProc, hwnd, msg, wParam, lParam);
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

static void HandleViewportPartLeftClick(int x, int y) {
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

static void HandleViewportPartRightClick(int x, int y) {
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

static void HandlePartsMouseWheel(WPARAM wParam) {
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

static LRESULT CALLBACK PartsPanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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
                bool interactive = (g_app.partsActionHover != PartsActionId::None || g_app.partsHoverRow >= 0);
                SetCursor(LoadCursor(nullptr, interactive ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_MOUSEMOVE: {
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
            auto* done = reinterpret_cast<VectorExportDoneResult*>(wParam);
            if (done) {
                const wchar_t* fmtName =
                    (done->fmt == idlv::VectorExportFormat::SVG) ? L"SVG" :
                    (done->fmt == idlv::VectorExportFormat::PDF) ? L"PDF" : L"DXF";
                if (done->ok) {
                    std::wstring fname = std::filesystem::path(done->filePath).filename().wstring();
                    std::wostringstream badge;
                    badge << L"已匯出 " << fmtName << L"｜" << done->segCount << L" 線段";
                    SetStatusBadge(false, badge.str(), true);

                    std::wostringstream msg;
                    msg << L"檔案：" << fname << L"\n"
                        << L"格式：" << fmtName << L" 真向量線稿（外輪廓 + 特徵線雙圖層）\n"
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
            idlv::UserPreferences prefs;
            prefs.lineArtMode       = g_app.lineArtMode;
            prefs.outerWidth        = g_app.outerWidth;
            prefs.innerWidth        = g_app.innerWidth;
            prefs.outerStyle        = static_cast<int>(g_app.outerStyle);
            prefs.showStepColors    = g_app.showStepColors;
            prefs.enableShading     = g_app.enableShading;
            prefs.usePerspective    = g_app.usePerspective;
            prefs.bgPreset          = static_cast<int>(g_app.bgPreset);
            prefs.transparentExport = g_app.transparentExport;
            prefs.pureLineArtExport = g_app.pureLineArtExport;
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

    // Restore persisted user preferences & check double-click file association status
    {
        idlv::UserPreferences prefs;
        if (idlv::LoadUserPreferences(prefs)) {
            g_app.lineArtMode       = prefs.lineArtMode;
            g_app.outerWidth        = std::clamp(prefs.outerWidth, 0.0f, 12.0f);
            g_app.innerWidth        = std::clamp(prefs.innerWidth, 0.0f, 5.0f);
            g_app.outerStyle        = static_cast<OuterLineStyle>(std::clamp(prefs.outerStyle, 0, 3));
            g_app.showStepColors    = prefs.showStepColors;
            g_app.enableShading     = prefs.enableShading;
            g_app.usePerspective    = prefs.usePerspective;
            g_app.bgPreset          = static_cast<ViewportBgPreset>(std::clamp(prefs.bgPreset, 0, kViewportBgCount - 1));
            g_app.transparentExport = prefs.transparentExport;
            g_app.pureLineArtExport = prefs.pureLineArtExport;
        }
        g_app.fileAssocEnabled = idlv::IsFileAssocRegistered();
    }

    g_app.baseDpiScale = QuerySystemDpiScale();
    g_app.dpiScale = g_app.baseDpiScale;
    g_app.panelWidth = Si(328.0f);
    g_app.topBarHeight = Si(46.0f);
    g_app.measureBarHeight = Si(42.0f);
    g_app.partsPanelWidth = Si(292.0f);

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

    // Automatically adapt initial window dimensions to each user's monitor work area
    RECT wa = {0, 0, 1440, 900};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    const int waW = std::max(800, static_cast<int>(wa.right - wa.left));
    const int waH = std::max(600, static_cast<int>(wa.bottom - wa.top));
    const int winW = std::min(waW - 32, std::max(Si(1320.0f), static_cast<int>(std::lround(waW * 0.82))));
    const int winH = std::min(waH - 32, std::max(Si(800.0f),  static_cast<int>(std::lround(waH * 0.84))));
    const int startX = wa.left + std::max(0, (waW - winW) / 2);
    const int startY = wa.top + std::max(0, (waH - winH) / 2);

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
        s_origPartsSearchProc = reinterpret_cast<WNDPROC>(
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

    ShowWindow(g_app.hwndMain, nCmdShow);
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
            RECT panelRc, partsRc, viewRc;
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
