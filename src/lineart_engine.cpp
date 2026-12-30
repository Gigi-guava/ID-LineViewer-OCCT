#include "app_internal.h"

// -----------------------------------------------------------------------------
// Custom OCCT GLSL Shader: Encodes 16-bit Depth (R,G) + View Normal |N.z| (B)
// -----------------------------------------------------------------------------

Handle(Graphic3d_ShaderProgram) CreateDepthNormalShader() {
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
void ComputeOuterSilhouetteData(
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
void ComputeOuterStyleWeights(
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
    bool pureLineArtTransparent,
    bool beautyHasActualBg,
    const std::vector<uint8_t>* translucentAlpha)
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

bool SaveBGRAtoPNG(const std::wstring& wpath, int width, int height, const uint8_t* bgraData) {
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
bool CopyBGRAtoClipboardForPPT(HWND owner, int width, int height, const uint8_t* bgraData) {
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
    bool guideWasShown = false;
    ScopedHideHighlight() {
        if (!g_app.context.IsNull()) {
            if (!g_app.highlightShape.IsNull() && g_app.context->IsDisplayed(g_app.highlightShape)) {
                g_app.context->Erase(g_app.highlightShape, Standard_False);
                wasShown = true;
            }
            if (!g_app.sectionGuideAis.IsNull() && g_app.context->IsDisplayed(g_app.sectionGuideAis)) {
                g_app.context->Erase(g_app.sectionGuideAis, Standard_False);
                guideWasShown = true;
            }
        }
    }
    ~ScopedHideHighlight() {
        if (!g_app.context.IsNull()) {
            if (wasShown && !g_app.highlightShape.IsNull()) {
                g_app.context->Display(g_app.highlightShape, AIS_Shaded, -1, Standard_False);
            }
            if (guideWasShown && !g_app.sectionGuideAis.IsNull()) {
                g_app.context->Display(g_app.sectionGuideAis, AIS_WireFrame, -1, Standard_False);
                g_app.context->Deactivate(g_app.sectionGuideAis);
            }
        }
    }
};

void ApplyViewportBackground(bool redrawView) {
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

bool CaptureBeautyAndDepthNormal(
    int w, int h,
    float renderScale,
    std::vector<uint8_t>& outBeautyRGB,
    std::vector<float>& outInnerInk,
    std::vector<uint8_t>& outObjMask,
    std::vector<float>& outDepth01,
    std::vector<float>& outNormalZ,
    bool& outHasValidDepth,
    bool keepViewportBgForTranslucent,
    std::vector<uint8_t>* outTranslucentAlpha)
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

int PickPartAtViewportPoint(int x, int y) {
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

void HideCompositeOverlay() {
    g_app.hasComposite = false;
    if (g_app.hwndViewComp && IsWindowVisible(g_app.hwndViewComp)) {
        ShowWindow(g_app.hwndViewComp, SW_HIDE);
    }
}


void RecompositeFromCache(const std::wstring& doneLabel) {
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

void UpdateCompositeView() {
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

void ScheduleRecomposite(UINT delayMs) {
    if (g_app.hwndViewGL) {
        SetTimer(g_app.hwndViewGL, TIMER_RECOMPOSITE, delayMs, nullptr);
    }
}

// -----------------------------------------------------------------------------
// Studio Soft Lighting & OCCT Shape Appearance (STEP Colors + Soft Shading)
// -----------------------------------------------------------------------------

void SetupSoftStudioLights() {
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

void ConfigureAspectSurface(const Handle(Graphic3d_AspectFillArea3d)& asp, const Quantity_Color& col, bool shaded) {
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

void BindColorsToParts() {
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

static bool g_sectionPureWhiteOverride = false;
static void ConfigureSectionCapAppearance(const Handle(Graphic3d_ClipPlane)& plane, bool pureWhiteOverride);

void ApplyShapeAppearance(bool recomputeGeometry, bool updateComposite) {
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

        if (g_app.sectionMode && !g_app.sectionClipPlane.IsNull()) {
            ConfigureSectionCapAppearance(g_app.sectionClipPlane, g_sectionPureWhiteOverride);
        }

        if (updateComposite && !g_app.view.IsNull()) {
            g_app.view->Redraw();
            UpdateCompositeView();
        }
    });
}

// PTC Creo Parametric Standard Coordinate System: +Y Up, +Z Front, +X Right
void ApplyCreoCameraOrientation(CreoView v) {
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

void InitPerPartAisObjects(bool resetCamera, bool fitCamera) {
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

int CountVisibleParts() {
    int vis = 0;
    for (const auto& p : g_app.parts) {
        if (p.visible) ++vis;
    }
    return vis;
}


// O(K_changed) instant visibility toggle: zero BRepBndLib, zero compound rebuild, zero VBO re-upload!
void SyncPartsVisibilityFast(
    bool refitCamera,
    bool debounceLineArt,
    const std::wstring& histLabel)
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

int CountTransparentPartsIn(const std::vector<int>& partIds) {
    int cnt = 0;
    const int n = static_cast<int>(g_app.parts.size());
    for (int idx : partIds) {
        if (idx >= 0 && idx < n && g_app.parts[static_cast<size_t>(idx)].userTransparent) {
            ++cnt;
        }
    }
    return cnt;
}

void TogglePartsTransparency(const std::vector<int>& partIds) {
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

bool CanUndo() {
    return g_app.historyIdx > 0 && g_app.historyIdx < static_cast<int>(g_app.history.size());
}

bool CanRedo() {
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

void ResetHistory(const std::wstring& label) {
    g_app.history.clear();
    g_app.history.push_back(CaptureCurrentSnapshot(label));
    g_app.historyIdx = 0;
    RepaintTopBarNow();
}

void PushHistorySnapshot(const std::wstring& label) {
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


void UndoHistory() {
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

void RedoHistory() {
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

void SetLineArtMode(bool enableLineArt, bool recordHistory) {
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

void SetViewportBgPreset(ViewportBgPreset preset, bool recordHistory) {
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
// 3D Live Cross-Section Engine (Hardware Graphic3d_ClipPlane + Solid Stencil Capping)
// -----------------------------------------------------------------------------

void RecomputeSectionBounds() {
    Bnd_Box box;
    if (!g_app.fullShape.IsNull()) {
        BRepBndLib::Add(g_app.fullShape, box, Standard_True);
    } else {
        for (const auto& p : g_app.parts) {
            if (!p.shape.IsNull()) {
                BRepBndLib::Add(p.shape, box, Standard_True);
            }
        }
    }

    if (box.IsVoid()) {
        g_app.sectionMin[0] = g_app.sectionMin[1] = g_app.sectionMin[2] = -50.0;
        g_app.sectionMax[0] = g_app.sectionMax[1] = g_app.sectionMax[2] =  50.0;
        g_app.sectionBoundsValid = false;
        return;
    }

    double x0 = 0.0, y0 = 0.0, z0 = 0.0, x1 = 0.0, y1 = 0.0, z1 = 0.0;
    box.Get(x0, y0, z0, x1, y1, z1);
    const double dx = std::max(1.0, x1 - x0);
    const double dy = std::max(1.0, y1 - y0);
    const double dz = std::max(1.0, z1 - z0);
    // Add 2% padding on both ends so slider 0% and 100% cleanly clear model boundaries
    g_app.sectionMin[0] = x0 - dx * 0.02;
    g_app.sectionMax[0] = x1 + dx * 0.02;
    g_app.sectionMin[1] = y0 - dy * 0.02;
    g_app.sectionMax[1] = y1 + dy * 0.02;
    g_app.sectionMin[2] = z0 - dz * 0.02;
    g_app.sectionMax[2] = z1 + dz * 0.02;
    g_app.sectionBoundsValid = true;
}

void GetActiveSectionPlaneEq(double& outNx, double& outNy, double& outNz, double& outD, double& outPosMm) {
    if (!g_app.sectionBoundsValid) RecomputeSectionBounds();
    const int ax = std::clamp(static_cast<int>(g_app.sectionAxis), 0, 2);
    const double t = std::clamp(static_cast<double>(g_app.sectionRatio), 0.0, 1.0);
    const double pos = g_app.sectionMin[ax] + t * (g_app.sectionMax[ax] - g_app.sectionMin[ax]);
    outPosMm = pos;

    // Default (not flipped) keeps coord <= pos (slices away +axis side facing the Iso camera!)
    const double sign = g_app.sectionFlip ? 1.0 : -1.0;
    outNx = (ax == 0) ? sign : 0.0;
    outNy = (ax == 1) ? sign : 0.0;
    outNz = (ax == 2) ? sign : 0.0;
    outD  = -sign * pos;
}

static void ConfigureSectionCapAppearance(const Handle(Graphic3d_ClipPlane)& plane, bool pureWhiteOverride) {
    if (plane.IsNull()) return;
    plane->SetCapping(g_app.sectionCapping);
    plane->SetCappingHatchOff();

    // Use each part's own active OpenGL material/color so:
    // - When '保留原模型內嵌上色' is ON: each part's cut cap matches its exact original STEP/model color
    //   (and uncolored parts automatically use the default model clay/white color).
    // - When '保留原模型內嵌上色' is OFF: every opaque part's cut cap matches the default uncolored model
    //   surface (clay white with soft shading ON, pure canvas white with soft shading OFF), while translucent
    //   parts keep matching translucent caps instead of turning opaque.
    // - During pure-white line-art export (pureWhiteOverride): force unlit pure white cap.
    const bool useShading = !pureWhiteOverride && g_app.enableShading;
    plane->SetUseObjectMaterial(!pureWhiteOverride);

    const Quantity_Color whiteCol(kCanvasR / 255.0, kCanvasG / 255.0, kCanvasB / 255.0, Quantity_TOC_RGB);
    const Quantity_Color clayWhite(0.95, 0.94, 0.92, Quantity_TOC_RGB);
    const Quantity_Color capCol = useShading ? clayWhite : whiteCol;

    Handle(Graphic3d_AspectFillArea3d) capAsp = new Graphic3d_AspectFillArea3d();
    capAsp->SetDistinguishOff();
    capAsp->SetInteriorStyle(Aspect_IS_SOLID);
    capAsp->SetHatchStyle(Aspect_HS_HORIZONTAL);
    capAsp->SetFaceCulling(Graphic3d_TypeOfBackfacingModel_DoubleSided);
    capAsp->SetShadingModel(useShading ? Graphic3d_TypeOfShadingModel_Phong : Graphic3d_TypeOfShadingModel_Unlit);
    const Quantity_ColorRGBA capRgba(capCol, 1.0f);
    capAsp->SetInteriorColor(capRgba);
    capAsp->SetBackInteriorColor(capRgba);

    Graphic3d_MaterialAspect capMat(Graphic3d_NameOfMaterial_Plastered);
    capMat.SetMaterialType(Graphic3d_MATERIAL_ASPECT);
    capMat.SetAmbientColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
    capMat.SetDiffuseColor(Quantity_Color(1.0, 1.0, 1.0, Quantity_TOC_RGB));
    capMat.SetSpecularColor(Quantity_Color(0.14, 0.14, 0.14, Quantity_TOC_RGB));
    capMat.SetEmissiveColor(Quantity_Color(0.0, 0.0, 0.0, Quantity_TOC_RGB));
    capMat.SetTransparency(0.0f);
    capMat.SetShininess(0.18f);
    capAsp->SetFrontMaterial(capMat);
    capAsp->SetBackMaterial(capMat);

    plane->SetCappingAspect(capAsp);
}

void SetSectionCappingPureWhiteOverride(bool enablePureWhite) {
    g_sectionPureWhiteOverride = enablePureWhite;
    if (!g_app.sectionMode || g_app.sectionClipPlane.IsNull()) return;
    SafeInvoke([&]() {
        ConfigureSectionCapAppearance(g_app.sectionClipPlane, g_sectionPureWhiteOverride);
    });
}

static void RemoveSectionGuideAis() {
    if (!g_app.context.IsNull() && !g_app.sectionGuideAis.IsNull()) {
        g_app.context->Remove(g_app.sectionGuideAis, Standard_False);
    }
    g_app.sectionGuideAis.Nullify();
}

static void RebuildSectionGuideAis() {
    RemoveSectionGuideAis();
    if (!g_app.sectionMode || !g_app.sectionShowGuide || g_app.context.IsNull()) return;
    if (!g_app.sectionBoundsValid) RecomputeSectionBounds();

    double nx = 0.0, ny = 0.0, nz = 0.0, cd = 0.0, pos = 0.0;
    GetActiveSectionPlaneEq(nx, ny, nz, cd, pos);

    const double dx = std::max(1.0, g_app.sectionMax[0] - g_app.sectionMin[0]);
    const double dy = std::max(1.0, g_app.sectionMax[1] - g_app.sectionMin[1]);
    const double dz = std::max(1.0, g_app.sectionMax[2] - g_app.sectionMin[2]);
    const double diag = std::sqrt(dx * dx + dy * dy + dz * dz);
    // Offset slightly (+0.001 * diag) into the kept half-space so the hardware clip plane never clips the guide wire!
    const double eps = diag * 0.001;
    const double padX = dx * 0.08, padY = dy * 0.08, padZ = dz * 0.08;

    gp_Pnt p0, p1, p2, p3;
    if (g_app.sectionAxis == SectionAxis::X) {
        const double x = pos + nx * eps;
        p0 = gp_Pnt(x, g_app.sectionMin[1] - padY, g_app.sectionMin[2] - padZ);
        p1 = gp_Pnt(x, g_app.sectionMax[1] + padY, g_app.sectionMin[2] - padZ);
        p2 = gp_Pnt(x, g_app.sectionMax[1] + padY, g_app.sectionMax[2] + padZ);
        p3 = gp_Pnt(x, g_app.sectionMin[1] - padY, g_app.sectionMax[2] + padZ);
    } else if (g_app.sectionAxis == SectionAxis::Y) {
        const double y = pos + ny * eps;
        p0 = gp_Pnt(g_app.sectionMin[0] - padX, y, g_app.sectionMin[2] - padZ);
        p1 = gp_Pnt(g_app.sectionMax[0] + padX, y, g_app.sectionMin[2] - padZ);
        p2 = gp_Pnt(g_app.sectionMax[0] + padX, y, g_app.sectionMax[2] + padZ);
        p3 = gp_Pnt(g_app.sectionMin[0] - padX, y, g_app.sectionMax[2] + padZ);
    } else {
        const double z = pos + nz * eps;
        p0 = gp_Pnt(g_app.sectionMin[0] - padX, g_app.sectionMin[1] - padY, z);
        p1 = gp_Pnt(g_app.sectionMax[0] + padX, g_app.sectionMin[1] - padY, z);
        p2 = gp_Pnt(g_app.sectionMax[0] + padX, g_app.sectionMax[1] + padY, z);
        p3 = gp_Pnt(g_app.sectionMin[0] - padX, g_app.sectionMax[1] + padY, z);
    }

    BRepBuilderAPI_MakePolygon poly(p0, p1, p2, p3, Standard_True);
    if (!poly.IsDone()) return;

    Handle(AIS_Shape) guide = new AIS_Shape(poly.Wire());
    guide->SetColor(Quantity_Color(0.95, 0.36, 0.10, Quantity_TOC_sRGB)); // #F25C19 Warm Orange
    guide->SetWidth(1.8);
    guide->SetZLayer(Graphic3d_ZLayerId_Default);
    g_app.sectionGuideAis = guide;
    g_app.context->Display(guide, AIS_WireFrame, -1, Standard_False);
    g_app.context->Deactivate(guide);
}

void ApplySectionClipPlane(bool redrawView, bool updateLineArt) {
    if (g_app.view.IsNull()) return;
    SafeInvoke([&]() {
        if (!g_app.sectionMode) {
            if (!g_app.sectionClipPlane.IsNull()) {
                g_app.sectionClipPlane->SetOn(false);
                g_app.view->RemoveClipPlane(g_app.sectionClipPlane);
            }
            RemoveSectionGuideAis();
        } else {
            double nx = 0.0, ny = 0.0, nz = 0.0, cd = 0.0, pos = 0.0;
            GetActiveSectionPlaneEq(nx, ny, nz, cd, pos);

            if (g_app.sectionClipPlane.IsNull()) {
                g_app.sectionClipPlane = new Graphic3d_ClipPlane();
            }
            g_app.sectionClipPlane->SetEquation(NCollection_Vec4<double>(nx, ny, nz, cd));
            ConfigureSectionCapAppearance(g_app.sectionClipPlane, g_sectionPureWhiteOverride);
            g_app.sectionClipPlane->SetOn(true);

            // Ensure attached to view exactly once
            bool alreadyAttached = false;
            if (!g_app.view->ClipPlanes().IsNull()) {
                for (Graphic3d_SequenceOfHClipPlane::Iterator it(*g_app.view->ClipPlanes()); it.More(); it.Next()) {
                    if (it.Value() == g_app.sectionClipPlane) {
                        alreadyAttached = true;
                        break;
                    }
                }
            }
            if (!alreadyAttached) {
                g_app.view->AddClipPlane(g_app.sectionClipPlane);
            }
            RebuildSectionGuideAis();
        }

        if (redrawView) {
            g_app.view->Redraw();
        }
    });

    if (updateLineArt && g_app.lineArtMode) {
        UpdateCompositeView();
    }
}

void ExitSectionMode(bool updateView) {
    if (!g_app.sectionMode) return;
    g_app.sectionMode = false;
    g_app.draggingSectionSlider = false;
    ApplySectionClipPlane(updateView && !g_app.lineArtMode, updateView && g_app.lineArtMode);
    LayoutMainChildWindows();
    RepaintTopBarNow();
    if (updateView) {
        SetStatusBadge(false, L"已關閉剖面檢視", true);
    }
}

void ToggleSectionMode() {
    if (g_app.sectionMode) {
        ExitSectionMode(true);
        return;
    }
    RecomputeSectionBounds();
    g_app.sectionMode = true;
    LayoutMainChildWindows();
    RepaintTopBarNow();
    RepaintSectionBarNow();
    ApplySectionClipPlane(!g_app.lineArtMode, g_app.lineArtMode);

    const wchar_t* axName = (g_app.sectionAxis == SectionAxis::X) ? L"X" :
                            (g_app.sectionAxis == SectionAxis::Y) ? L"Y" : L"Z";
    SetStatusBadge(false, std::wstring(L"剖面模式｜") + axName + L" 軸即時切面（拖曳滑桿或滾輪微調）", true);
}

void OrientCameraToSectionPlane() {
    if (!g_app.sectionMode || g_app.view.IsNull()) return;
    SafeInvoke([&]() {
        double nx = 0.0, ny = 0.0, nz = 0.0, cd = 0.0, pos = 0.0;
        GetActiveSectionPlaneEq(nx, ny, nz, cd, pos);

        // Cut face normal points toward (-nx, -ny, -nz); orient camera to look directly at the cut face!
        g_app.view->SetProj(-nx, -ny, -nz);
        if (g_app.sectionAxis == SectionAxis::Y) {
            g_app.view->SetUp(0.0, 0.0, -1.0);
        } else {
            g_app.view->SetUp(0.0, 1.0, 0.0);
        }
        g_app.view->FitAll(0.08, Standard_False);
        g_app.view->ZFitAll(2.0);
        g_app.view->Redraw();
    });
    if (g_app.lineArtMode) {
        UpdateCompositeView();
    }
    SetStatusBadge(false, L"已正視剖切平面", true);
}


