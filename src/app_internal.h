#pragma once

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
#include <Aspect_HatchStyle.hxx>
#include <Graphic3d_AspectFillArea3d.hxx>
#include <Graphic3d_BufferType.hxx>
#include <Graphic3d_Camera.hxx>
#include <Graphic3d_ClipPlane.hxx>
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
#define TIMER_VEC_EXPORT_TICK  2005

#ifndef WM_DPICHANGED
#define WM_DPICHANGED        0x02E0
#endif

// Pure crisp white 3D canvas
static constexpr uint8_t kCanvasR = 255;
static constexpr uint8_t kCanvasG = 255;
static constexpr uint8_t kCanvasB = 255;

// Warm Orange + Cream Palette (BeetBuh inspired)
inline const Gdiplus::Color kColSidebarBg(255, 250, 243, 232);   // #FAF3E8 淡黃暖米底
inline const Gdiplus::Color kColCardBg(255, 255, 251, 245);      // #FFFBF5 奶油白卡片
inline const Gdiplus::Color kColCardBorder(255, 232, 214, 194);  // #E8D6C2 溫潤邊框
inline const Gdiplus::Color kColFooterBg(255, 243, 231, 215);    // #F3E7D7 淺杏資訊底
inline const Gdiplus::Color kColOrange(255, 242, 92, 25);        // #F25C19 活力設計橘
inline const Gdiplus::Color kColOrangeHover(255, 217, 75, 15);   // #D94B0F 深橘懸停
inline const Gdiplus::Color kColOrangeSoft(255, 253, 228, 210);  // #FDE4D2 淡橘徽章底
inline const Gdiplus::Color kColOrangeText(255, 198, 60, 8);     // #C63C08 深橘數值字
inline const Gdiplus::Color kColDark(255, 28, 25, 22);           // #1C1916 深墨黑主色
inline const Gdiplus::Color kColDarkHover(255, 52, 47, 42);      // #342F2A 深墨懸停
inline const Gdiplus::Color kColSection(255, 78, 66, 55);        // #4E4237 清晰暖深棕
inline const Gdiplus::Color kColInfoText(255, 68, 57, 48);       // #443930 清晰資訊文字
inline const Gdiplus::Color kColTrackBg(255, 232, 215, 198);     // #E8D7C6 滑軌底色
inline const Gdiplus::Color kColToggleOff(255, 218, 200, 181);   // #DAC8B5 開關關閉色
inline const Gdiplus::Color kColDivider(255, 230, 212, 192);     // #E6D4C0 分隔線
inline const Gdiplus::Color kColWhite(255, 255, 255, 255);
inline const Gdiplus::Color kColSuccess(255, 34, 139, 76);       // #228B4C 複製成功綠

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
    BtnSection,
    BtnPartsToggle,
    BtnCopyImage
};

enum class SectionAxis {
    X = 0,
    Y = 1,
    Z = 2
};

enum class SectionBarItemId {
    None = 0,
    AxisX,
    AxisY,
    AxisZ,
    Flip,
    Slider,
    ToggleCap,
    ToggleGuide,
    LookNormal,
    ResetMid,
    ExitSection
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

inline const ViewportBgSpec kViewportBgSpecs[kViewportBgCount] = {
    {L"純白",     255, 255, 255, 255, 255, 255, false},
    {L"淺灰棚拍", 206, 212, 220, 236, 240, 245, true},
    {L"Creo 藍",  78,  114, 154, 178, 202, 226, true},
    {L"暖灰紙",   218, 208, 195, 238, 232, 222, true},
    {L"深灰護眼", 58,  65,  76,  86,  95,  108, true}
};

inline const ViewportBgSpec& GetViewportBgSpec(ViewportBgPreset p) {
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
    Section,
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

struct SectionBarLayout {
    UiRect badgeTitle;
    UiRect btnAxisX;
    UiRect btnAxisY;
    UiRect btnAxisZ;
    UiRect btnFlip;
    UiRect sliderHit;
    UiRect sliderTrack;
    UiRect readoutBox;
    UiRect btnCap;
    UiRect btnGuide;
    UiRect btnLookNormal;
    UiRect btnResetMid;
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
    UiRect btnSection;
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
    bool canceled = false;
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
    HWND hwndSectionBar = nullptr;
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
    int sectionBarHeight = 42;
    int partsPanelWidth = 292;
    float partsPanelLogicalW = 292.0f;
    bool resizingPartsPanel = false;
    int partsResizeStartX = 0;
    float partsResizeStartLogicalW = 292.0f;

    // 3D Live Cross-Section (Clipping Plane + Solid Capping + Wireframe Guide) state
    bool sectionMode = false;
    SectionAxis sectionAxis = SectionAxis::X;
    bool sectionFlip = false;
    float sectionRatio = 0.50f;             // [0..1] along active axis bounding range
    bool sectionCapping = true;             // Solid stencil capping fill across cut face
    bool sectionShowGuide = true;           // Subtle warm-orange wireframe cut plane frame
    double sectionMin[3] = {-50.0, -50.0, -50.0};
    double sectionMax[3] = { 50.0,  50.0,  50.0};
    bool sectionBoundsValid = false;
    Handle(Graphic3d_ClipPlane) sectionClipPlane;
    Handle(AIS_Shape) sectionGuideAis;
    SectionBarLayout sectionLayout;
    SectionBarItemId sectionHover = SectionBarItemId::None;
    SectionBarItemId sectionPressed = SectionBarItemId::None;
    bool draggingSectionSlider = false;
    bool trackingSectionBar = false;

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
    WNDPROC origPartsSearchProc = nullptr;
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
    std::atomic<bool> cancelVectorExport{false};
    std::atomic<double> vecExportProgress{0.0};
    std::chrono::steady_clock::time_point vecExportStartTime;
    std::mutex vecExportMutex;
    std::wstring vecExportStageText;
    std::wstring vecExportFmtLabel;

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

extern AppState g_app;

inline bool IsPartSelected(int idx) {
    if (idx < 0) return false;
    return std::find(g_app.selectedParts.begin(), g_app.selectedParts.end(), idx) != g_app.selectedParts.end();
}

inline bool HasVisibleTranslucentPart() {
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

inline void ClearSelectedParts() {
    g_app.selectedParts.clear();
    g_app.primarySelectedPart = -1;
}

inline void SetSingleSelectedPart(int idx) {
    g_app.selectedParts.clear();
    if (idx >= 0 && idx < static_cast<int>(g_app.parts.size())) {
        g_app.selectedParts.push_back(idx);
        g_app.primarySelectedPart = idx;
    } else {
        g_app.primarySelectedPart = -1;
    }
}

inline void TogglePartSelection(int idx) {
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

inline int CountVisibleSelectedParts() {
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
// Shared Crash-Resilience & DPI Inline Helpers
// -----------------------------------------------------------------------------

void WriteDiagLog(const std::string& msg);
bool CallWithSEH(void (*fn)(void*), void* ctx, DWORD* outCode);

template <typename Fn>
inline bool SafeInvoke(Fn&& fn, std::wstring* outError = nullptr) {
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

inline float Sf(float px) { return px * g_app.dpiScale; }
inline int Si(float px) { return static_cast<int>(std::lround(px * g_app.dpiScale)); }

// -----------------------------------------------------------------------------
// Cross-Module Declarations
// -----------------------------------------------------------------------------

// --- Core & Main Window (src/main.cpp) ---
void ApplyThemedTitleBar(HWND hwnd);
std::string WideToUtf8(const std::wstring& w);
std::wstring Utf8ToWide(const std::string& s);
std::wstring FormatFloat1(float val);
void RepaintPanelNow();
void RepaintTopBarNow();
void RepaintPartsPanelNow();
void SetStatusBadge(bool busy, const std::wstring& text, bool repaintImmediately = true);
void LayoutMainChildWindows();

// --- Line-Art Silhouette Engine, Studio Appearance & Undo/Redo (src/lineart_engine.cpp) ---
Handle(Graphic3d_ShaderProgram) CreateDepthNormalShader();
void ComputeOuterSilhouetteData(
    int w, int h,
    const std::vector<uint8_t>& objMask,
    std::vector<float>& outDist,
    std::vector<int>& outNearest,
    std::vector<int>& outSeeds);
void ComputeOuterStyleWeights(
    int w, int h,
    const std::vector<uint8_t>& objMask,
    const std::vector<float>& depth01,
    bool hasValidDepth,
    const std::vector<int>& outerSeeds,
    OuterLineStyle style,
    std::vector<float>& outWeights);
void CompositeLineArtBGRA(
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
    const std::vector<uint8_t>* translucentAlpha = nullptr);
bool SaveBGRAtoPNG(const std::wstring& wpath, int width, int height, const uint8_t* bgraData);
bool CopyBGRAtoClipboardForPPT(HWND owner, int width, int height, const uint8_t* bgraData);
void ApplyViewportBackground(bool redrawView = false);
bool CaptureBeautyAndDepthNormal(
    int w, int h, float renderScale,
    std::vector<uint8_t>& outBeautyRGB,
    std::vector<float>& outInnerInk,
    std::vector<uint8_t>& outObjMask,
    std::vector<float>& outDepth01,
    std::vector<float>& outNormalZ,
    bool& outHasValidDepth,
    bool keepViewportBgForTranslucent = false,
    std::vector<uint8_t>* outTranslucentAlpha = nullptr);
int PickPartAtViewportPoint(int x, int y);
void HideCompositeOverlay();
void RecompositeFromCache(const std::wstring& doneLabel = L"");
void UpdateCompositeView();
void ScheduleRecomposite(UINT delayMs = 140);
void SetupSoftStudioLights();
void ConfigureAspectSurface(const Handle(Graphic3d_AspectFillArea3d)& asp, const Quantity_Color& col, bool shaded);
void BindColorsToParts();
void ApplyShapeAppearance(bool recomputeGeometry, bool updateComposite);
void ApplyCreoCameraOrientation(CreoView v);
void InitPerPartAisObjects(bool resetCamera, bool fitCamera);
int CountVisibleParts();
void SyncPartsVisibilityFast(bool refitCamera, bool debounceLineArt = false, const std::wstring& histLabel = L"");
int CountTransparentPartsIn(const std::vector<int>& partIds);
void TogglePartsTransparency(const std::vector<int>& partIds);
bool CanUndo();
bool CanRedo();
void ResetHistory(const std::wstring& label = L"初始狀態");
void PushHistorySnapshot(const std::wstring& label);
void UndoHistory();
void RedoHistory();
void SetLineArtMode(bool enableLineArt, bool recordHistory = true);
void SetViewportBgPreset(ViewportBgPreset preset, bool recordHistory = true);
void RecomputeSectionBounds();
void GetActiveSectionPlaneEq(double& outNx, double& outNy, double& outNz, double& outD, double& outPosMm);
void SetSectionCappingPureWhiteOverride(bool enablePureWhite);
void ApplySectionClipPlane(bool redrawView = true, bool updateLineArt = false);
void ToggleSectionMode();
void ExitSectionMode(bool updateView = true);
void OrientCameraToSectionPlane();

// --- Creo 3D Measurement Engine (src/measure_engine.cpp) ---
bool CopyTextToClipboard(HWND owner, const std::wstring& txt);
std::wstring FormatMm(double v, int prec = 2);
void ClearMeasureHoverVisual(bool redraw = false);
void RebuildMeasureBBoxVisual();
void ClearMeasureEntities(bool redraw = true);
bool IsMeasureTargetPart(int partIdx);
void ActivateMeasureSelectionModes();
void HandleMeasureViewportHover(int x, int y);
void HandleMeasureViewportClick(int x, int y);
void SetMeasureTool(MeasureTool tool);
void ToggleMeasureBBox();
void ExitMeasureMode(bool restoreScene = true);
void EnterMeasureMode(const std::vector<int>& partIds, bool wholeAsm = false);

// --- Model Importer, Vector/PNG Exporters & Creo Navigation (src/model_loader.cpp) ---
void DisplayShape(
    const TopoDS_Shape& shape,
    const std::vector<ShapeColorPair>& colors,
    const std::vector<PartEntry>& parts,
    const std::vector<TreeNode>& treeNodes,
    const gp_Pnt& center,
    const std::wstring& infoText);
TopoDS_Shape BuildDefaultDemoShape(
    gp_Pnt& outCenter,
    std::vector<ShapeColorPair>& outColors,
    std::vector<PartEntry>& outParts,
    std::vector<TreeNode>& outTree);
void LoadStepAsync(std::wstring wpath);
void OpenStepDialog();
void StartVectorExportDialog(idlv::VectorExportFormat fmt);
void SaveScreenshotDialog();
void CopyCurrentViewToClipboard(CopyMode mode = CopyMode::Current);
void OrbitCameraAroundPivot(int dx, int dy);
void ResetAndFitView();
void SetCreoView(CreoView orient);
void HandleViewMouseWheel(WPARAM wParam, int clientX, int clientY);
void StartNavInteraction(NavMode mode, int x, int y);
void HandleMiddleDown(int x, int y);
void FinishNavInteraction();

// --- Model Tree & Viewport Part Picking (src/model_tree.cpp) ---
std::wstring ToLowerWStr(std::wstring s);
void RebuildVisibleTreeRows();
LRESULT CALLBACK PartsSearchEditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void HandleViewportPartLeftClick(int x, int y);
void HandleViewportPartRightClick(int x, int y);
void HandlePartsMouseWheel(WPARAM wParam);
LRESULT CALLBACK PartsPanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

// --- Custom GDI+ UI Panels, Toolbars & Themed Dialogs (src/ui_panels.cpp) ---
void FillRoundRect(Gdiplus::Graphics& g, const UiRect& rc, float r, const Gdiplus::Color& col);
void DrawRoundRectBorder(Gdiplus::Graphics& g, const UiRect& rc, float r, const Gdiplus::Color& col, float width);
void DrawPillButton(
    Gdiplus::Graphics& g,
    const UiRect& rc,
    const std::wstring& label,
    const Gdiplus::Font& font,
    const Gdiplus::Color& bg,
    const Gdiplus::Color& border,
    const Gdiplus::Color& textCol,
    bool drawBorder,
    bool orangeAccentDot = false);
void ShowThemedNoticeDialog(
    HWND owner,
    const std::wstring& title,
    const std::wstring& headline,
    const std::wstring& body,
    bool isError = false);
UINT ShowThemedPopupMenu(
    HWND owner,
    POINT screenPt,
    const std::vector<ThemedMenuItem>& items,
    bool alignRight = false);
void CloseInlinePxEditor(bool commit);
void HandlePanelMouseWheel(WPARAM wParam);
void BeginPendingViewportClick(bool isLeft, int x, int y);
LRESULT CALLBACK PanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK BgBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void HideQuickBar();
void PositionQuickBar();
void ShowQuickBarAtViewportPoint(int viewX, int viewY);
LRESULT CALLBACK QuickBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK MeasureBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK MeasureCardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void RepaintSectionBarNow();
void HandleSectionBarMouseWheel(WPARAM wParam);
LRESULT CALLBACK SectionBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void SchedulePartsVisibilityApply(bool refitCamera, const std::wstring& historyLabel = L"");
LRESULT CALLBACK TopBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
