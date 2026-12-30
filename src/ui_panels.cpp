#include "app_internal.h"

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

void FillRoundRect(Gdiplus::Graphics& g, const UiRect& rc, float r, const Gdiplus::Color& col) {
    Gdiplus::GraphicsPath path;
    AddRoundRect(path, rc.x, rc.y, rc.w, rc.h, r);
    Gdiplus::SolidBrush br(col);
    g.FillPath(&br, &path);
}

void DrawRoundRectBorder(Gdiplus::Graphics& g, const UiRect& rc, float r, const Gdiplus::Color& col, float width) {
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
    const bool showProgBar = g_app.isLoading.load() || g_app.isExportingVector.load();
    const float statusH = showProgBar ? Sf(62.0f) : Sf(28.0f);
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

void DrawPillButton(
    Gdiplus::Graphics& g,
    const UiRect& rc,
    const std::wstring& label,
    const Gdiplus::Font& font,
    const Gdiplus::Color& bg,
    const Gdiplus::Color& border,
    const Gdiplus::Color& textCol,
    bool drawBorder,
    bool orangeAccentDot)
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

void ShowThemedNoticeDialog(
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
        case ThemedMenuIcon::Section: {
            // Half-sliced CAD block with crisp vertical cutting plane + hatched left half
            const float d = r * 0.85f;
            Gdiplus::SolidBrush fillBr(Gdiplus::Color(70, col.GetR(), col.GetG(), col.GetB()));
            g.FillRectangle(&fillBr, cx - d, cy - d * 0.72f, d, d * 1.44f);
            g.DrawRectangle(&p, cx - d, cy - d * 0.72f, d, d * 1.44f);
            Gdiplus::Pen dashP(col, Sf(1.35f));
            dashP.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawRectangle(&dashP, cx, cy - d * 0.72f, d, d * 1.44f);
            Gdiplus::Pen cutP(col, Sf(2.0f));
            cutP.SetStartCap(Gdiplus::LineCapRound);
            cutP.SetEndCap(Gdiplus::LineCapRound);
            g.DrawLine(&cutP, cx, cy - d * 1.08f, cx, cy + d * 1.08f);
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

UINT ShowThemedPopupMenu(
    HWND owner,
    POINT screenPt,
    const std::vector<ThemedMenuItem>& items,
    bool alignRight)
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

        // 2. Live Status / Flat 2D Walking Cat Progress Bar (for both Model Loading & Vector Export!)
        const bool isLoadingNow = g_app.isLoading.load();
        const bool isVecExportNow = !isLoadingNow && g_app.isExportingVector.load();
        if (isLoadingNow || isVecExportNow) {
            const double rawProg = isLoadingNow
                                       ? g_app.loadProgress.load(std::memory_order_relaxed)
                                       : g_app.vecExportProgress.load(std::memory_order_relaxed);
            double prog = std::clamp(rawProg, 0.0, 1.0);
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
        if (g_app.isExportingVector.load()) {
            const int vpct = static_cast<int>(std::lround(
                std::clamp(g_app.vecExportProgress.load(std::memory_order_relaxed), 0.0, 1.0) * 100.0));
            const bool canceling = g_app.cancelVectorExport.load(std::memory_order_relaxed);
            std::wstring cancelLbl = canceling
                                         ? L"正在取消向量匯出..."
                                         : (L"✕ 取消向量匯出 (" + std::to_wstring(vpct) + L"%)");
            DrawPillButton(g, L.btnExportVector, cancelLbl, fMiniPill,
                           vecHov ? kColOrangeHover : kColOrange,
                           kColOrange, kColWhite, false);
        } else {
            DrawPillButton(g, L.btnExportVector, L"匯出向量線稿 (SVG / PDF / DXF) ▾", fMiniPill,
                           vecHov ? kColOrangeSoft : kColSidebarBg,
                           vecHov ? kColOrange : kColCardBorder,
                           vecHov ? kColOrangeText : kColDark, true);
        }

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

void CloseInlinePxEditor(bool commit) {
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

void HandlePanelMouseWheel(WPARAM wParam) {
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
                if (g_app.isExportingVector.load()) {
                    g_app.cancelVectorExport = true;
                    SetStatusBadge(true, L"正在取消向量匯出...", true);
                    break;
                }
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


void BeginPendingViewportClick(bool isLeft, int x, int y) {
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

LRESULT CALLBACK PanelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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

LRESULT CALLBACK BgBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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

void HideQuickBar() {
    g_app.quickBarVisible = false;
    g_app.quickHover = QuickBarBtnId::None;
    if (g_app.hwndQuickBar && IsWindowVisible(g_app.hwndQuickBar)) {
        ShowWindow(g_app.hwndQuickBar, SW_HIDE);
    }
}

void PositionQuickBar() {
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

void ShowQuickBarAtViewportPoint(int viewX, int viewY) {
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

LRESULT CALLBACK QuickBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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

LRESULT CALLBACK MeasureBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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

LRESULT CALLBACK MeasureCardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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
// 3D Live Cross-Section Control Bar (X/Y/Z | Flip | Live Slider | Cap | Guide | Normal)
// -----------------------------------------------------------------------------

void RepaintSectionBarNow() {
    if (!g_app.hwndSectionBar || !g_app.sectionMode) return;
    InvalidateRect(g_app.hwndSectionBar, nullptr, FALSE);
    UpdateWindow(g_app.hwndSectionBar);
}

static void ComputeSectionBarLayout(int w, int h) {
    auto& S = g_app.sectionLayout;
    const float bh = Sf(26.0f);
    const float by = (static_cast<float>(h) - bh) * 0.5f;
    const float gap = Sf(5.0f);
    float x = Sf(12.0f);

    // Left badge + X / Y / Z segmented axis pills + Flip button
    S.badgeTitle = {x, by, Sf(58.0f), bh}; x += S.badgeTitle.w + Sf(8.0f);

    const float axW = Sf(32.0f);
    S.btnAxisX = {x, by, axW, bh}; x += axW + Sf(3.0f);
    S.btnAxisY = {x, by, axW, bh}; x += axW + Sf(3.0f);
    S.btnAxisZ = {x, by, axW, bh}; x += axW + Sf(7.0f);

    S.btnFlip = {x, by, Sf(54.0f), bh}; x += S.btnFlip.w + Sf(10.0f);

    // Right-aligned ergonomic actions
    float rx = static_cast<float>(w) - Sf(12.0f);
    const float exitW  = Sf(30.0f);
    const float midW   = Sf(44.0f);
    const float normW  = Sf(48.0f);
    const float guideW = Sf(54.0f);
    const float capW   = Sf(54.0f);

    S.btnExit       = {rx - exitW,  by, exitW,  bh}; rx = S.btnExit.x - gap;
    S.btnResetMid   = {rx - midW,   by, midW,   bh}; rx = S.btnResetMid.x - gap;
    S.btnLookNormal = {rx - normW,  by, normW,  bh}; rx = S.btnLookNormal.x - Sf(7.0f);
    S.btnGuide      = {rx - guideW, by, guideW, bh}; rx = S.btnGuide.x - gap;
    S.btnCap        = {rx - capW,   by, capW,   bh}; rx = S.btnCap.x - Sf(10.0f);

    // Live mm readout badge right beside the right-side controls
    const float readW = Sf(94.0f);
    S.readoutBox = {rx - readW, by, readW, bh};
    const float sliderRight = S.readoutBox.x - Sf(10.0f);
    const float sliderW = std::max(Sf(64.0f), sliderRight - x);
    S.sliderHit   = {x, by, sliderW, bh};
    S.sliderTrack = {x + Sf(7.0f), by + (bh - Sf(6.0f)) * 0.5f, std::max(Sf(24.0f), sliderW - Sf(14.0f)), Sf(6.0f)};
}

static SectionBarItemId HitTestSectionBar(float mx, float my) {
    const auto& S = g_app.sectionLayout;
    if (S.btnExit.Contains(mx, my))       return SectionBarItemId::ExitSection;
    if (S.btnResetMid.Contains(mx, my))   return SectionBarItemId::ResetMid;
    if (S.btnLookNormal.Contains(mx, my)) return SectionBarItemId::LookNormal;
    if (S.btnGuide.Contains(mx, my))      return SectionBarItemId::ToggleGuide;
    if (S.btnCap.Contains(mx, my))        return SectionBarItemId::ToggleCap;
    if (S.btnAxisX.Contains(mx, my))      return SectionBarItemId::AxisX;
    if (S.btnAxisY.Contains(mx, my))      return SectionBarItemId::AxisY;
    if (S.btnAxisZ.Contains(mx, my))      return SectionBarItemId::AxisZ;
    if (S.btnFlip.Contains(mx, my))       return SectionBarItemId::Flip;
    if (S.sliderHit.Contains(mx, my))     return SectionBarItemId::Slider;
    return SectionBarItemId::None;
}

static void UpdateSectionSliderFromMouseX(float mx, bool isRelease) {
    const auto& tr = g_app.sectionLayout.sliderTrack;
    if (tr.w <= 1.0f) return;
    const float ratio = std::clamp((mx - tr.x) / tr.w, 0.0f, 1.0f);
    const bool changed = (std::fabs(ratio - g_app.sectionRatio) > 0.0005f);
    g_app.sectionRatio = ratio;

    if (g_app.lineArtMode && !isRelease) {
        // Real-time 60fps OpenGL slicing while dragging, crisp 2x Line-Art recomposite on release!
        HideCompositeOverlay();
        ApplySectionClipPlane(true, false);
    } else if (changed || isRelease) {
        ApplySectionClipPlane(!g_app.lineArtMode, g_app.lineArtMode && isRelease);
    }
    if (g_app.hwndSectionBar) {
        InvalidateRect(g_app.hwndSectionBar, nullptr, FALSE);
        UpdateWindow(g_app.hwndSectionBar);
    }
}

void HandleSectionBarMouseWheel(WPARAM wParam) {
    if (!g_app.sectionMode || g_app.isLoading.load()) return;
    const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    const bool fine = (GetKeyState(VK_SHIFT) < 0);
    const float step = fine ? 0.0025f : 0.015f;
    g_app.sectionRatio = std::clamp(g_app.sectionRatio + (delta > 0 ? step : -step), 0.0f, 1.0f);
    if (g_app.lineArtMode) {
        HideCompositeOverlay();
        ApplySectionClipPlane(true, false);
        ScheduleRecomposite(120);
    } else {
        ApplySectionClipPlane(true, false);
    }
    RepaintSectionBarNow();
}

static void PaintSectionBar(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    const int w = std::max(1, static_cast<int>(rc.right - rc.left));
    const int h = std::max(1, static_cast<int>(rc.bottom - rc.top));
    ComputeSectionBarLayout(w, h);

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(memDC, memBmp));

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        // Warm cream bar matching MeasureBar seamlessly
        Gdiplus::SolidBrush bgBr(kColCardBg);
        g.FillRectangle(&bgBr, 0, 0, w, h);
        Gdiplus::Pen botPen(kColCardBorder, 1.0f);
        g.DrawLine(&botPen, 0.0f, static_cast<float>(h - 1), static_cast<float>(w), static_cast<float>(h - 1));

        Gdiplus::FontFamily ff(L"Microsoft JhengHei");
        Gdiplus::Font fBtn(&ff, Sf(11.6f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font fBadge(&ff, Sf(11.2f), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        const auto& S = g_app.sectionLayout;
        auto isHov = [](SectionBarItemId id) { return g_app.sectionHover == id || g_app.sectionPressed == id; };

        // 1. Left warm-orange Section badge
        FillRoundRect(g, S.badgeTitle, S.badgeTitle.h * 0.5f, kColOrangeSoft);
        DrawRoundRectBorder(g, S.badgeTitle, S.badgeTitle.h * 0.5f, Gdiplus::Color(150, 242, 92, 25), Sf(1.0f));
        DrawThemedMenuIcon(g, ThemedMenuIcon::Section,
                           S.badgeTitle.x + Sf(13.0f), S.badgeTitle.y + S.badgeTitle.h * 0.5f,
                           Sf(11.0f), kColOrange);
        Gdiplus::StringFormat sfL;
        sfL.SetAlignment(Gdiplus::StringAlignmentNear);
        sfL.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush orgTxBr(kColOrangeText);
        g.DrawString(L"剖面", -1, &fBadge,
                     Gdiplus::RectF(S.badgeTitle.x + Sf(23.0f), S.badgeTitle.y, S.badgeTitle.w - Sf(25.0f), S.badgeTitle.h),
                     &sfL, &orgTxBr);

        // 2. X / Y / Z axis selector pills with crisp CAD axis color indicator dots
        auto drawAxisPill = [&](const UiRect& r, SectionBarItemId id, SectionAxis ax,
                                const wchar_t* txt, const Gdiplus::Color& axisDotCol) {
            const bool sel = (g_app.sectionAxis == ax);
            const bool hov = isHov(id);
            Gdiplus::Color bg = sel ? kColDark : (hov ? kColOrangeSoft : kColSidebarBg);
            Gdiplus::Color bd = sel ? kColDark : (hov ? kColOrange : kColCardBorder);
            Gdiplus::Color tc = sel ? kColWhite : (hov ? kColOrangeText : kColDark);
            FillRoundRect(g, r, r.h * 0.5f, bg);
            if (!sel) DrawRoundRectBorder(g, r, r.h * 0.5f, bd, Sf(1.1f));

            const float dotD = Sf(5.6f);
            Gdiplus::SolidBrush dBr(axisDotCol);
            g.FillEllipse(&dBr, r.x + Sf(6.5f), r.y + (r.h - dotD) * 0.5f, dotD, dotD);

            Gdiplus::StringFormat sfC;
            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush tBr(tc);
            g.DrawString(txt, -1, &fBtn, Gdiplus::RectF(r.x + Sf(10.0f), r.y, r.w - Sf(12.0f), r.h), &sfC, &tBr);
        };
        drawAxisPill(S.btnAxisX, SectionBarItemId::AxisX, SectionAxis::X, L"X", Gdiplus::Color(255, 224, 72, 54));
        drawAxisPill(S.btnAxisY, SectionBarItemId::AxisY, SectionAxis::Y, L"Y", Gdiplus::Color(255, 48, 168, 86));
        drawAxisPill(S.btnAxisZ, SectionBarItemId::AxisZ, SectionAxis::Z, L"Z", Gdiplus::Color(255, 46, 128, 228));

        // 3. Flip direction pill
        {
            const bool hov = isHov(SectionBarItemId::Flip);
            const bool flipped = g_app.sectionFlip;
            Gdiplus::Color bg = flipped ? kColOrangeSoft : (hov ? kColOrangeSoft : kColSidebarBg);
            Gdiplus::Color bd = (flipped || hov) ? kColOrange : kColCardBorder;
            Gdiplus::Color tc = (flipped || hov) ? kColOrangeText : kColDark;
            DrawPillButton(g, S.btnFlip, L"⇄ 反轉", fBadge, bg, bd, tc, true);
        }

        // 4. Interactive Section Position Slider
        if (S.sliderTrack.w > Sf(20.0f)) {
            const float t = std::clamp(g_app.sectionRatio, 0.0f, 1.0f);
            FillRoundRect(g, S.sliderTrack, S.sliderTrack.h * 0.5f, kColTrackBg);

            // Subtle 50% center tick mark on track
            const float midX = S.sliderTrack.x + S.sliderTrack.w * 0.5f;
            Gdiplus::Pen tickPen(Gdiplus::Color(150, 175, 152, 130), Sf(1.2f));
            g.DrawLine(&tickPen, midX, S.sliderTrack.y - Sf(3.5f), midX, S.sliderTrack.y + S.sliderTrack.h + Sf(3.5f));

            const float fillW = std::max(S.sliderTrack.h, S.sliderTrack.w * t);
            UiRect fillRc = {S.sliderTrack.x, S.sliderTrack.y, fillW, S.sliderTrack.h};
            FillRoundRect(g, fillRc, S.sliderTrack.h * 0.5f, kColOrange);

            const float kx = S.sliderTrack.x + S.sliderTrack.w * t;
            const float ky = S.sliderTrack.y + S.sliderTrack.h * 0.5f;
            const bool slHot = g_app.draggingSectionSlider || isHov(SectionBarItemId::Slider);
            if (slHot) {
                const float hr = Sf(11.5f);
                Gdiplus::SolidBrush haloBr(Gdiplus::Color(55, 242, 92, 25));
                g.FillEllipse(&haloBr, kx - hr, ky - hr, hr * 2.0f, hr * 2.0f);
            }
            const float kr = slHot ? Sf(7.6f) : Sf(6.8f);
            Gdiplus::SolidBrush kBg(kColWhite);
            Gdiplus::Pen kRim(kColOrange, Sf(2.4f));
            g.FillEllipse(&kBg, kx - kr, ky - kr, kr * 2.0f, kr * 2.0f);
            g.DrawEllipse(&kRim, kx - kr, ky - kr, kr * 2.0f, kr * 2.0f);
        }

        // 5. Live mm Coordinate Readout Badge
        {
            double nx = 0.0, ny = 0.0, nz = 0.0, cd = 0.0, posMm = 0.0;
            GetActiveSectionPlaneEq(nx, ny, nz, cd, posMm);
            const wchar_t* axLbl = (g_app.sectionAxis == SectionAxis::X) ? L"X" :
                                   (g_app.sectionAxis == SectionAxis::Y) ? L"Y" : L"Z";
            std::wostringstream oss;
            oss << axLbl << L" = " << std::fixed << std::setprecision(1) << posMm << L" mm";
            FillRoundRect(g, S.readoutBox, Sf(8.0f), kColSidebarBg);
            DrawRoundRectBorder(g, S.readoutBox, Sf(8.0f), kColCardBorder, Sf(1.0f));
            Gdiplus::StringFormat sfC;
            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::SolidBrush dTx(kColDark);
            g.DrawString(oss.str().c_str(), -1, &fBadge,
                         Gdiplus::RectF(S.readoutBox.x, S.readoutBox.y, S.readoutBox.w, S.readoutBox.h),
                         &sfC, &dTx);
        }

        // 6. Right-side quick toggle pills: Cap Fill | Guide Frame | Look Normal | Reset 50% | Close
        auto drawSecToggle = [&](const UiRect& r, SectionBarItemId id, bool on, const wchar_t* txt) {
            const bool hov = isHov(id);
            Gdiplus::Color bg = on ? kColOrangeSoft : (hov ? kColOrangeSoft : kColSidebarBg);
            Gdiplus::Color bd = (on || hov) ? kColOrange : kColCardBorder;
            Gdiplus::Color tc = on ? kColOrangeText : (hov ? kColOrangeText : kColSection);
            FillRoundRect(g, r, r.h * 0.5f, bg);
            DrawRoundRectBorder(g, r, r.h * 0.5f, bd, Sf(1.1f));
            const float dotD = Sf(5.8f);
            Gdiplus::SolidBrush dBr(on ? kColOrange : kColToggleOff);
            g.FillEllipse(&dBr, r.x + Sf(7.5f), r.y + (r.h - dotD) * 0.5f, dotD, dotD);
            Gdiplus::StringFormat sfC;
            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush tBr(tc);
            g.DrawString(txt, -1, &fBadge, Gdiplus::RectF(r.x + Sf(11.0f), r.y, r.w - Sf(13.0f), r.h), &sfC, &tBr);
        };
        drawSecToggle(S.btnCap,   SectionBarItemId::ToggleCap,   g_app.sectionCapping,   L"封口");
        drawSecToggle(S.btnGuide, SectionBarItemId::ToggleGuide, g_app.sectionShowGuide, L"框線");

        const bool normHov = isHov(SectionBarItemId::LookNormal);
        DrawPillButton(g, S.btnLookNormal, L"正視", fBadge,
                       normHov ? kColOrange : kColSidebarBg,
                       normHov ? kColOrange : kColCardBorder,
                       normHov ? kColWhite : kColDark, !normHov);

        const bool midHov = isHov(SectionBarItemId::ResetMid);
        DrawPillButton(g, S.btnResetMid, L"歸中", fBadge,
                       midHov ? kColOrangeSoft : kColSidebarBg,
                       midHov ? kColOrange : kColCardBorder,
                       midHov ? kColOrangeText : kColDark, true);

        const bool exitHov = isHov(SectionBarItemId::ExitSection);
        DrawPillButton(g, S.btnExit, L"✕", fBtn,
                       exitHov ? kColOrange : kColDark,
                       exitHov ? kColOrange : kColDark,
                       kColWhite, false);
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

LRESULT CALLBACK SectionBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            PaintSectionBar(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT) {
                const bool interactive = g_app.draggingSectionSlider || g_app.sectionHover != SectionBarItemId::None;
                SetCursor(LoadCursor(nullptr, interactive ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            const float mx = static_cast<float>(GET_X_LPARAM(lParam));
            const float my = static_cast<float>(GET_Y_LPARAM(lParam));
            if (g_app.draggingSectionSlider) {
                UpdateSectionSliderFromMouseX(mx, false);
                return 0;
            }
            if (!g_app.trackingSectionBar) {
                TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                g_app.trackingSectionBar = true;
            }
            SectionBarItemId hit = HitTestSectionBar(mx, my);
            if (hit != g_app.sectionHover) {
                g_app.sectionHover = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            g_app.trackingSectionBar = false;
            if (g_app.sectionHover != SectionBarItemId::None) {
                g_app.sectionHover = SectionBarItemId::None;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSEWHEEL: {
            HandleSectionBarMouseWheel(wParam);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            if (g_app.isLoading.load()) return 0;
            const float mx = static_cast<float>(GET_X_LPARAM(lParam));
            const float my = static_cast<float>(GET_Y_LPARAM(lParam));
            SectionBarItemId hit = HitTestSectionBar(mx, my);
            if (hit == SectionBarItemId::Slider) {
                g_app.draggingSectionSlider = true;
                SetCapture(hwnd);
                UpdateSectionSliderFromMouseX(mx, false);
                return 0;
            }
            if (hit != SectionBarItemId::None) {
                g_app.sectionPressed = hit;
                SetCapture(hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            const float mx = static_cast<float>(GET_X_LPARAM(lParam));
            const float my = static_cast<float>(GET_Y_LPARAM(lParam));
            if (g_app.draggingSectionSlider) {
                g_app.draggingSectionSlider = false;
                if (GetCapture() == hwnd) ReleaseCapture();
                UpdateSectionSliderFromMouseX(mx, true);
                return 0;
            }
            if (g_app.sectionPressed != SectionBarItemId::None) {
                SectionBarItemId pressed = g_app.sectionPressed;
                g_app.sectionPressed = SectionBarItemId::None;
                if (GetCapture() == hwnd) ReleaseCapture();
                SectionBarItemId hit = HitTestSectionBar(mx, my);
                if (hit == pressed) {
                    switch (pressed) {
                        case SectionBarItemId::AxisX:
                            g_app.sectionAxis = SectionAxis::X;
                            ApplySectionClipPlane(!g_app.lineArtMode, g_app.lineArtMode);
                            SetStatusBadge(false, L"剖面軸向｜X 軸", true);
                            break;
                        case SectionBarItemId::AxisY:
                            g_app.sectionAxis = SectionAxis::Y;
                            ApplySectionClipPlane(!g_app.lineArtMode, g_app.lineArtMode);
                            SetStatusBadge(false, L"剖面軸向｜Y 軸", true);
                            break;
                        case SectionBarItemId::AxisZ:
                            g_app.sectionAxis = SectionAxis::Z;
                            ApplySectionClipPlane(!g_app.lineArtMode, g_app.lineArtMode);
                            SetStatusBadge(false, L"剖面軸向｜Z 軸", true);
                            break;
                        case SectionBarItemId::Flip:
                            g_app.sectionFlip = !g_app.sectionFlip;
                            ApplySectionClipPlane(!g_app.lineArtMode, g_app.lineArtMode);
                            SetStatusBadge(false, L"已反轉剖面保留方向", true);
                            break;
                        case SectionBarItemId::ToggleCap:
                            g_app.sectionCapping = !g_app.sectionCapping;
                            ApplySectionClipPlane(!g_app.lineArtMode, g_app.lineArtMode);
                            SetStatusBadge(false, g_app.sectionCapping ? L"剖面封口｜開啟實心填色" : L"剖面封口｜關閉（中空透視）", true);
                            break;
                        case SectionBarItemId::ToggleGuide:
                            g_app.sectionShowGuide = !g_app.sectionShowGuide;
                            ApplySectionClipPlane(!g_app.lineArtMode, false);
                            break;
                        case SectionBarItemId::LookNormal:
                            OrientCameraToSectionPlane();
                            break;
                        case SectionBarItemId::ResetMid:
                            g_app.sectionRatio = 0.50f;
                            ApplySectionClipPlane(!g_app.lineArtMode, g_app.lineArtMode);
                            SetStatusBadge(false, L"剖面位置已歸中 (50%)", true);
                            break;
                        case SectionBarItemId::ExitSection:
                            ExitSectionMode(true);
                            return 0;
                        default:
                            break;
                    }
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_CAPTURECHANGED: {
            if (g_app.draggingSectionSlider) {
                g_app.draggingSectionSlider = false;
                if (g_app.lineArtMode) ScheduleRecomposite(80);
            }
            g_app.sectionPressed = SectionBarItemId::None;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void SchedulePartsVisibilityApply(bool refitCamera, const std::wstring& historyLabel) {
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
    T.btnPerspective = {x, by, Sf(58.0f), bh};
    x += T.btnPerspective.w + Sf(8.0f);

    // Whole-Assembly Measure Mode & 3D Section toggle pills right beside Perspective
    T.btnMeasure = {x, by, Sf(84.0f), bh};
    x += T.btnMeasure.w + Sf(6.0f);
    T.btnSection = {x, by, Sf(66.0f), bh};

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
    if (T.btnSection.Contains(x, y) && T.btnSection.x + T.btnSection.w < rightLimit) {
        return TopBarItemId::BtnSection;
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

        // Subtle vertical separator 3 + Whole-Assembly Measure Mode & 3D Section toggle pills
        if (T.btnMeasure.x + T.btnMeasure.w < rightLimit) {
            float sep3X = T.btnPerspective.x + T.btnPerspective.w + Sf(4.0f);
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
                               T.btnMeasure.x + Sf(13.5f), T.btnMeasure.y + T.btnMeasure.h * 0.5f,
                               Sf(11.6f), mIc);
            Gdiplus::StringFormat sfMeas;
            sfMeas.SetAlignment(Gdiplus::StringAlignmentNear);
            sfMeas.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfMeas.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::SolidBrush mTxBr(mTc);
            g.DrawString(L"尺寸模式", -1, &fBtnSm,
                         Gdiplus::RectF(T.btnMeasure.x + Sf(24.0f), T.btnMeasure.y,
                                        T.btnMeasure.w - Sf(27.0f), T.btnMeasure.h),
                         &sfMeas, &mTxBr);
        }

        if (T.btnSection.x + T.btnSection.w < rightLimit) {
            const bool sOn = g_app.sectionMode;
            const bool sHov = isHov(TopBarItemId::BtnSection);
            Gdiplus::Color sBg = sOn ? kColOrange : (sHov ? kColOrangeSoft : kColCardBg);
            Gdiplus::Color sBd = (sOn || sHov) ? kColOrange : kColCardBorder;
            Gdiplus::Color sTc = sOn ? kColWhite : (sHov ? kColOrangeText : kColDark);
            Gdiplus::Color sIc = sOn ? kColWhite : (sHov ? kColOrange : kColSection);

            FillRoundRect(g, T.btnSection, T.btnSection.h * 0.5f, sBg);
            if (!sOn) {
                DrawRoundRectBorder(g, T.btnSection, T.btnSection.h * 0.5f, sBd, Sf(1.2f));
            }
            DrawThemedMenuIcon(g, ThemedMenuIcon::Section,
                               T.btnSection.x + Sf(14.0f), T.btnSection.y + T.btnSection.h * 0.5f,
                               Sf(11.4f), sIc);
            Gdiplus::StringFormat sfSec;
            sfSec.SetAlignment(Gdiplus::StringAlignmentNear);
            sfSec.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfSec.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::SolidBrush sTxBr(sTc);
            g.DrawString(L"剖面", -1, &fBtnSm,
                         Gdiplus::RectF(T.btnSection.x + Sf(25.0f), T.btnSection.y,
                                        T.btnSection.w - Sf(28.0f), T.btnSection.h),
                         &sfSec, &sTxBr);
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
            case TopBarItemId::BtnSection:
                ToggleSectionMode();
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

LRESULT CALLBACK TopBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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

