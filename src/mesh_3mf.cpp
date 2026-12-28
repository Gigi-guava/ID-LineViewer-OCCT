#include "mesh_3mf.h"

#include <zlib.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <unordered_map>

#ifndef IDLV_HEADLESS_TEST
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRep_Builder.hxx>
#include <Poly_Triangle.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#endif

namespace idlv {

static inline uint16_t ReadLE16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

static inline uint32_t ReadLE32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

static std::string ToLowerAscii(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return s;
}

bool ExtractZipEntryFromMemory(
    const uint8_t* zipData,
    size_t zipSize,
    const std::string& targetPathLower,
    std::string& outContent,
    bool suffixMatch)
{
    outContent.clear();
    if (!zipData || zipSize < 22) return false;

    // Locate End of Central Directory (EOCD) signature 0x06054b50 from tail
    const size_t minOff = (zipSize > 65557) ? (zipSize - 65557) : 0;
    size_t eocdPos = std::string::npos;
    for (size_t i = zipSize - 22 + 1; i-- > minOff;) {
        if (ReadLE32(zipData + i) == 0x06054b50u) {
            eocdPos = i;
            break;
        }
    }
    if (eocdPos == std::string::npos) return false;

    const uint16_t numEntries = ReadLE16(zipData + eocdPos + 10);
    const uint32_t cdSize     = ReadLE32(zipData + eocdPos + 12);
    const uint32_t cdOffset   = ReadLE32(zipData + eocdPos + 16);
    if (static_cast<size_t>(cdOffset) + static_cast<size_t>(cdSize) > zipSize) return false;

    size_t pos = cdOffset;
    const size_t cdEnd = static_cast<size_t>(cdOffset) + static_cast<size_t>(cdSize);

    for (uint16_t idx = 0; idx < numEntries && pos + 46 <= cdEnd; ++idx) {
        if (ReadLE32(zipData + pos) != 0x02014b50u) break;
        const uint16_t method     = ReadLE16(zipData + pos + 10);
        const uint32_t compSize   = ReadLE32(zipData + pos + 20);
        const uint32_t uncompSize = ReadLE32(zipData + pos + 24);
        const uint16_t nameLen    = ReadLE16(zipData + pos + 28);
        const uint16_t extraLen   = ReadLE16(zipData + pos + 30);
        const uint16_t commLen    = ReadLE16(zipData + pos + 32);
        const uint32_t lfhOffset  = ReadLE32(zipData + pos + 42);

        if (pos + 46 + nameLen > cdEnd) break;
        std::string entryName(reinterpret_cast<const char*>(zipData + pos + 46), nameLen);
        pos += 46u + nameLen + extraLen + commLen;

        std::string norm = ToLowerAscii(entryName);
        std::replace(norm.begin(), norm.end(), '\\', '/');
        if (!norm.empty() && norm[0] == '/') norm.erase(norm.begin());

        bool matched = false;
        if (!suffixMatch) {
            matched = (norm == targetPathLower);
        } else {
            matched = (norm.size() >= targetPathLower.size() &&
                       norm.compare(norm.size() - targetPathLower.size(), targetPathLower.size(), targetPathLower) == 0);
        }
        if (!matched) continue;

        // Read Local File Header (0x04034b50) to find exact compressed payload start
        if (static_cast<size_t>(lfhOffset) + 30 > zipSize) return false;
        if (ReadLE32(zipData + lfhOffset) != 0x04034b50u) return false;
        const uint16_t lfhNameLen  = ReadLE16(zipData + lfhOffset + 26);
        const uint16_t lfhExtraLen = ReadLE16(zipData + lfhOffset + 28);
        const size_t dataStart = static_cast<size_t>(lfhOffset) + 30u + lfhNameLen + lfhExtraLen;
        if (dataStart + static_cast<size_t>(compSize) > zipSize) return false;

        // Guard against zip bombs (cap single 3MF XML model at 256 MB)
        if (uncompSize > 256u * 1024u * 1024u) return false;

        if (method == 0) {
            outContent.assign(reinterpret_cast<const char*>(zipData + dataStart), compSize);
            return true;
        } else if (method == 8) {
            z_stream zs = {};
            if (inflateInit2(&zs, -MAX_WBITS) != Z_OK) return false;
            zs.next_in  = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(zipData + dataStart));
            zs.avail_in = static_cast<uInt>(compSize);

            std::string buf;
            buf.resize(std::max<size_t>(uncompSize, 1024));
            size_t totalOut = 0;
            int ret = Z_OK;
            while (ret == Z_OK) {
                if (totalOut >= buf.size()) {
                    if (buf.size() >= 256u * 1024u * 1024u) {
                        inflateEnd(&zs);
                        return false;
                    }
                    buf.resize(buf.size() * 2);
                }
                zs.next_out  = reinterpret_cast<Bytef*>(&buf[totalOut]);
                zs.avail_out = static_cast<uInt>(buf.size() - totalOut);
                ret = inflate(&zs, Z_NO_FLUSH);
                totalOut = zs.total_out;
                if (ret == Z_STREAM_END) break;
                if (ret != Z_OK && ret != Z_BUF_ERROR) {
                    inflateEnd(&zs);
                    return false;
                }
                if (ret == Z_BUF_ERROR && zs.avail_in == 0) break;
            }
            inflateEnd(&zs);
            buf.resize(totalOut);
            outContent = std::move(buf);
            return !outContent.empty();
        }
        return false;
    }

    return false;
}

// -----------------------------------------------------------------------------
// Lightweight, resilient 3MF XML parser (handles namespaces, basematerials,
// colorgroups, components with 3x4 affine transforms, and unit scaling to mm)
// -----------------------------------------------------------------------------

struct Mat3x4 {
    // 3MF 3x4 row-vector transform:
    // x' = x*m[0] + y*m[3] + z*m[6] + m[9]
    // y' = x*m[1] + y*m[4] + z*m[7] + m[10]
    // z' = x*m[2] + y*m[5] + z*m[8] + m[11]
    double m[12] = {1, 0, 0,  0, 1, 0,  0, 0, 1,  0, 0, 0};

    MeshVec3 Apply(const MeshVec3& p) const {
        return {
            p.x * m[0] + p.y * m[3] + p.z * m[6] + m[9],
            p.x * m[1] + p.y * m[4] + p.z * m[7] + m[10],
            p.x * m[2] + p.y * m[5] + p.z * m[8] + m[11]
        };
    }

    // Compose child local transform followed by parent transform (v' = (v * child) * parent)
    static Mat3x4 Multiply(const Mat3x4& child, const Mat3x4& parent) {
        Mat3x4 r;
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                r.m[row * 3 + col] =
                    child.m[row * 3 + 0] * parent.m[0 * 3 + col] +
                    child.m[row * 3 + 1] * parent.m[1 * 3 + col] +
                    child.m[row * 3 + 2] * parent.m[2 * 3 + col];
            }
        }
        for (int col = 0; col < 3; ++col) {
            r.m[9 + col] =
                child.m[9]  * parent.m[0 * 3 + col] +
                child.m[10] * parent.m[1 * 3 + col] +
                child.m[11] * parent.m[2 * 3 + col] +
                parent.m[9 + col];
        }
        return r;
    }
};

static bool ParseHexColor(const std::string& s, uint8_t& r, uint8_t& g, uint8_t& b) {
    size_t pos = 0;
    while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
    if (pos < s.size() && s[pos] == '#') ++pos;
    if (s.size() - pos < 6) return false;
    auto hexVal = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    int h[6];
    for (int i = 0; i < 6; ++i) {
        h[i] = hexVal(s[pos + static_cast<size_t>(i)]);
        if (h[i] < 0) return false;
    }
    r = static_cast<uint8_t>((h[0] << 4) | h[1]);
    g = static_cast<uint8_t>((h[2] << 4) | h[3]);
    b = static_cast<uint8_t>((h[4] << 4) | h[5]);
    return true;
}

static bool ParseMat3x4(const std::string& s, Mat3x4& out) {
    std::istringstream iss(s);
    iss.imbue(std::locale::classic());
    double vals[12];
    for (int i = 0; i < 12; ++i) {
        if (!(iss >> vals[i])) return false;
    }
    for (int i = 0; i < 12; ++i) out.m[i] = vals[i];
    return true;
}

static std::string StripXmlNamespace(const std::string& name) {
    size_t colon = name.find(':');
    return (colon == std::string::npos) ? name : name.substr(colon + 1);
}

static std::string DecodeXmlEntities(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '&') {
            if (s.compare(i, 4, "&lt;") == 0)       { out.push_back('<');  i += 3; continue; }
            if (s.compare(i, 4, "&gt;") == 0)       { out.push_back('>');  i += 3; continue; }
            if (s.compare(i, 5, "&amp;") == 0)      { out.push_back('&');  i += 4; continue; }
            if (s.compare(i, 6, "&quot;") == 0)     { out.push_back('"');  i += 5; continue; }
            if (s.compare(i, 6, "&apos;") == 0)     { out.push_back('\''); i += 5; continue; }
        }
        out.push_back(s[i]);
    }
    return out;
}

static void ParseXmlAttributes(
    const char* p,
    const char* end,
    std::unordered_map<std::string, std::string>& attrs)
{
    attrs.clear();
    while (p < end) {
        while (p < end && std::isspace(static_cast<unsigned char>(*p))) ++p;
        if (p >= end || *p == '/' || *p == '>' || *p == '?') break;
        const char* kStart = p;
        while (p < end && !std::isspace(static_cast<unsigned char>(*p)) && *p != '=' && *p != '>' && *p != '/') ++p;
        std::string key = ToLowerAscii(StripXmlNamespace(std::string(kStart, p)));
        while (p < end && std::isspace(static_cast<unsigned char>(*p))) ++p;
        if (p >= end || *p != '=') continue;
        ++p;
        while (p < end && std::isspace(static_cast<unsigned char>(*p))) ++p;
        if (p >= end) break;
        char quote = *p;
        if (quote != '"' && quote != '\'') continue;
        ++p;
        const char* vStart = p;
        while (p < end && *p != quote) ++p;
        std::string val = DecodeXmlEntities(std::string(vStart, p));
        if (p < end) ++p;
        attrs[std::move(key)] = std::move(val);
    }
}

bool Parse3MFModelXml(
    const std::string& xml,
    std::vector<MeshPartData>& outParts,
    std::string& outError)
{
    outParts.clear();
    outError.clear();
    if (xml.empty()) {
        outError = "Empty 3MF model XML";
        return false;
    }

    struct ColorRGB { uint8_t r, g, b; };
    struct CompRef { int objectId = -1; Mat3x4 xform; };
    struct ObjDef {
        int id = -1;
        std::string name;
        int pid = -1;
        int pindex = 0;
        std::vector<MeshVec3> verts;
        std::vector<MeshTri> tris;
        std::vector<CompRef> comps;
        bool hasTriColor = false;
        ColorRGB triColor = {220, 220, 220};
    };
    struct BuildItem {
        int objectId = -1;
        Mat3x4 xform;
    };

    double unitScaleToMm = 1.0;
    std::unordered_map<int, std::vector<ColorRGB>> colorGroups;
    std::unordered_map<int, ObjDef> objects;
    std::vector<BuildItem> buildItems;

    int curMatGroupId = -1;
    int curObjId = -1;
    bool inMesh = false;
    std::unordered_map<std::string, std::string> attrs;

    const char* p = xml.data();
    const char* end = p + xml.size();

    while (p < end) {
        const char* lt = static_cast<const char*>(std::memchr(p, '<', static_cast<size_t>(end - p)));
        if (!lt) break;
        p = lt + 1;
        if (p >= end) break;

        // Skip comments and processing instructions
        if (*p == '!' && (end - p) >= 3 && p[1] == '-' && p[2] == '-') {
            const char* cEnd = std::strstr(p + 3, "-->");
            if (!cEnd) break;
            p = cEnd + 3;
            continue;
        }
        if (*p == '?' || *p == '!') {
            const char* gt = static_cast<const char*>(std::memchr(p, '>', static_cast<size_t>(end - p)));
            if (!gt) break;
            p = gt + 1;
            continue;
        }

        const bool isClose = (*p == '/');
        if (isClose) ++p;

        const char* tagStart = p;
        while (p < end && !std::isspace(static_cast<unsigned char>(*p)) && *p != '>' && *p != '/') ++p;
        std::string tag = ToLowerAscii(StripXmlNamespace(std::string(tagStart, p)));

        const char* gt = static_cast<const char*>(std::memchr(p, '>', static_cast<size_t>(end - p)));
        if (!gt) break;
        const bool isSelfClose = (gt > p && *(gt - 1) == '/');

        if (isClose) {
            if (tag == "object") {
                curObjId = -1;
                inMesh = false;
            } else if (tag == "mesh") {
                inMesh = false;
            } else if (tag == "basematerials" || tag == "colorgroup") {
                curMatGroupId = -1;
            }
            p = gt + 1;
            continue;
        }

        ParseXmlAttributes(p, isSelfClose ? (gt - 1) : gt, attrs);
        p = gt + 1;

        if (tag == "model") {
            auto it = attrs.find("unit");
            if (it != attrs.end()) {
                std::string u = ToLowerAscii(it->second);
                if (u == "inch") unitScaleToMm = 25.4;
                else if (u == "meter") unitScaleToMm = 1000.0;
                else if (u == "centimeter") unitScaleToMm = 10.0;
                else if (u == "foot") unitScaleToMm = 304.8;
                else if (u == "micron") unitScaleToMm = 0.001;
                else unitScaleToMm = 1.0;
            }
        } else if (tag == "basematerials" || tag == "colorgroup") {
            auto it = attrs.find("id");
            if (it != attrs.end()) {
                curMatGroupId = std::atoi(it->second.c_str());
                colorGroups[curMatGroupId];
            }
        } else if ((tag == "base" || tag == "color") && curMatGroupId >= 0) {
            auto it = attrs.find("displaycolor");
            if (it == attrs.end()) it = attrs.find("color");
            ColorRGB c = {220, 220, 220};
            if (it != attrs.end()) {
                ParseHexColor(it->second, c.r, c.g, c.b);
            }
            colorGroups[curMatGroupId].push_back(c);
        } else if (tag == "object") {
            auto itId = attrs.find("id");
            if (itId != attrs.end()) {
                curObjId = std::atoi(itId->second.c_str());
                ObjDef& obj = objects[curObjId];
                obj.id = curObjId;
                auto itName = attrs.find("name");
                if (itName != attrs.end()) obj.name = itName->second;
                auto itPid = attrs.find("pid");
                if (itPid != attrs.end()) obj.pid = std::atoi(itPid->second.c_str());
                auto itPidx = attrs.find("pindex");
                if (itPidx != attrs.end()) obj.pindex = std::atoi(itPidx->second.c_str());
                if (isSelfClose) curObjId = -1;
            }
        } else if (tag == "mesh" && curObjId >= 0) {
            inMesh = !isSelfClose;
        } else if (tag == "vertex" && curObjId >= 0 && inMesh) {
            auto ix = attrs.find("x"), iy = attrs.find("y"), iz = attrs.find("z");
            if (ix != attrs.end() && iy != attrs.end() && iz != attrs.end()) {
                objects[curObjId].verts.push_back({
                    std::strtod(ix->second.c_str(), nullptr) * unitScaleToMm,
                    std::strtod(iy->second.c_str(), nullptr) * unitScaleToMm,
                    std::strtod(iz->second.c_str(), nullptr) * unitScaleToMm
                });
            }
        } else if (tag == "triangle" && curObjId >= 0 && inMesh) {
            auto i1 = attrs.find("v1"), i2 = attrs.find("v2"), i3 = attrs.find("v3");
            if (i1 != attrs.end() && i2 != attrs.end() && i3 != attrs.end()) {
                ObjDef& obj = objects[curObjId];
                obj.tris.push_back({
                    static_cast<uint32_t>(std::strtoul(i1->second.c_str(), nullptr, 10)),
                    static_cast<uint32_t>(std::strtoul(i2->second.c_str(), nullptr, 10)),
                    static_cast<uint32_t>(std::strtoul(i3->second.c_str(), nullptr, 10))
                });
                if (!obj.hasTriColor) {
                    auto itPid = attrs.find("pid");
                    auto itP1  = attrs.find("p1");
                    if (itPid != attrs.end()) {
                        int gId = std::atoi(itPid->second.c_str());
                        int cIdx = (itP1 != attrs.end()) ? std::atoi(itP1->second.c_str()) : 0;
                        auto git = colorGroups.find(gId);
                        if (git != colorGroups.end() && cIdx >= 0 && static_cast<size_t>(cIdx) < git->second.size()) {
                            obj.triColor = git->second[static_cast<size_t>(cIdx)];
                            obj.hasTriColor = true;
                        }
                    }
                }
            }
        } else if (tag == "component" && curObjId >= 0) {
            auto itOid = attrs.find("objectid");
            if (itOid != attrs.end()) {
                CompRef cr;
                cr.objectId = std::atoi(itOid->second.c_str());
                auto itTf = attrs.find("transform");
                if (itTf != attrs.end()) {
                    ParseMat3x4(itTf->second, cr.xform);
                    cr.xform.m[9]  *= unitScaleToMm;
                    cr.xform.m[10] *= unitScaleToMm;
                    cr.xform.m[11] *= unitScaleToMm;
                }
                objects[curObjId].comps.push_back(cr);
            }
        } else if (tag == "item") {
            auto itOid = attrs.find("objectid");
            if (itOid != attrs.end()) {
                BuildItem bi;
                bi.objectId = std::atoi(itOid->second.c_str());
                auto itTf = attrs.find("transform");
                if (itTf != attrs.end()) {
                    ParseMat3x4(itTf->second, bi.xform);
                    bi.xform.m[9]  *= unitScaleToMm;
                    bi.xform.m[10] *= unitScaleToMm;
                    bi.xform.m[11] *= unitScaleToMm;
                }
                buildItems.push_back(bi);
            }
        }
    }

    auto resolveColor = [&](const ObjDef& obj, bool& hasCol, ColorRGB& col) {
        hasCol = false;
        if (obj.pid >= 0) {
            auto git = colorGroups.find(obj.pid);
            if (git != colorGroups.end() && obj.pindex >= 0 && static_cast<size_t>(obj.pindex) < git->second.size()) {
                col = git->second[static_cast<size_t>(obj.pindex)];
                hasCol = true;
                return;
            }
        }
        if (obj.hasTriColor) {
            col = obj.triColor;
            hasCol = true;
        }
    };

    // Recursively flatten build items & components into concrete MeshPartData instances
    std::function<void(int, const Mat3x4&, int)> emitObject = [&](int objId, const Mat3x4& worldXf, int depth) {
        if (depth > 16) return;
        auto it = objects.find(objId);
        if (it == objects.end()) return;
        const ObjDef& obj = it->second;

        if (!obj.verts.empty() && !obj.tris.empty()) {
            MeshPartData part;
            part.name = obj.name.empty() ? ("Part_" + std::to_string(obj.id)) : obj.name;
            part.vertices.reserve(obj.verts.size());
            for (const auto& v : obj.verts) {
                part.vertices.push_back(worldXf.Apply(v));
            }
            const size_t nV = part.vertices.size();
            part.triangles.reserve(obj.tris.size());
            for (const auto& t : obj.tris) {
                if (t.v1 < nV && t.v2 < nV && t.v3 < nV && t.v1 != t.v2 && t.v2 != t.v3 && t.v3 != t.v1) {
                    part.triangles.push_back(t);
                }
            }
            ColorRGB c;
            resolveColor(obj, part.hasColor, c);
            if (part.hasColor) {
                part.r = c.r; part.g = c.g; part.b = c.b;
            }
            if (!part.triangles.empty()) {
                outParts.push_back(std::move(part));
            }
        }
        for (const auto& comp : obj.comps) {
            emitObject(comp.objectId, Mat3x4::Multiply(comp.xform, worldXf), depth + 1);
        }
    };

    if (!buildItems.empty()) {
        for (const auto& bi : buildItems) {
            emitObject(bi.objectId, bi.xform, 0);
        }
    } else {
        Mat3x4 ident;
        for (const auto& kv : objects) {
            if (!kv.second.tris.empty()) {
                emitObject(kv.first, ident, 0);
            }
        }
    }

    if (outParts.empty()) {
        outError = "No valid 3D mesh geometry found in 3MF model";
        return false;
    }
    return true;
}

bool Load3MFFromMemory(
    const uint8_t* zipData,
    size_t zipSize,
    std::vector<MeshPartData>& outParts,
    std::string& outError)
{
    std::string modelXml;
    if (!ExtractZipEntryFromMemory(zipData, zipSize, "3d/3dmodel.model", modelXml, false)) {
        if (!ExtractZipEntryFromMemory(zipData, zipSize, ".model", modelXml, true)) {
            outError = "Could not locate 3D/3dmodel.model inside 3MF archive";
            return false;
        }
    }
    return Parse3MFModelXml(modelXml, outParts, outError);
}

bool Load3MFFromFile(
    const std::wstring& wpath,
    std::vector<MeshPartData>& outParts,
    std::wstring& outError)
{
    outParts.clear();
    outError.clear();

    std::ifstream ifs(std::filesystem::path(wpath), std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        outError = L"無法開啟 3MF 檔案（請確認檔案存在且未被其他程式鎖定）。";
        return false;
    }
    const std::streamsize sz = ifs.tellg();
    if (sz < 22 || sz > 512ll * 1024ll * 1024ll) {
        outError = L"3MF 檔案格式無效或超過支援大小上限。";
        return false;
    }
    ifs.seekg(0, std::ios::beg);
    std::vector<uint8_t> raw(static_cast<size_t>(sz));
    if (!ifs.read(reinterpret_cast<char*>(raw.data()), sz)) {
        outError = L"讀取 3MF 檔案失敗。";
        return false;
    }

    std::string errAscii;
    if (!Load3MFFromMemory(raw.data(), raw.size(), outParts, errAscii)) {
        outError = L"3MF 解析失敗（" + std::wstring(errAscii.begin(), errAscii.end()) + L"）。";
        return false;
    }
    return true;
}

#ifndef IDLV_HEADLESS_TEST

TopoDS_Shape BuildOcctShapeFromTriangulation(
    const Handle(Poly_Triangulation)& tri,
    double creaseAngleDeg)
{
    if (tri.IsNull() || tri->NbNodes() < 3 || tri->NbTriangles() < 1) {
        return TopoDS_Shape();
    }

    BRep_Builder builder;
    TopoDS_Face face;
    builder.MakeFace(face, tri);

    // Extract sharp crease edges (dihedral angle > creaseAngleDeg) & open boundary edges
    // so STL and 3MF meshes render crisp CAD-like feature lines in Line-Art & Pure Viewer modes!
    const int nTris = tri->NbTriangles();
    const int nNodes = tri->NbNodes();
    const double cosThresh = std::cos(creaseAngleDeg * (3.14159265358979323846 / 180.0));

    // Quantized spatial vertex welding key so STL triangle-soup (unshared vertices) still detects creases!
    struct VKey {
        int64_t x, y, z;
        bool operator==(const VKey& o) const { return x == o.x && y == o.y && z == o.z; }
    };
    struct VKeyHash {
        size_t operator()(const VKey& k) const {
            size_t h = static_cast<size_t>(k.x) * 73856093u;
            h ^= static_cast<size_t>(k.y) * 19349663u;
            h ^= static_cast<size_t>(k.z) * 83492791u;
            return h;
        }
    };

    std::vector<int> weldedId(static_cast<size_t>(nNodes) + 1, 0);
    std::vector<gp_Pnt> weldedPts;
    weldedPts.reserve(static_cast<size_t>(nNodes));
    {
        std::unordered_map<VKey, int, VKeyHash> vmap;
        vmap.reserve(static_cast<size_t>(nNodes));
        for (int i = 1; i <= nNodes; ++i) {
            const gp_Pnt p = tri->Node(i);
            VKey k{
                static_cast<int64_t>(std::llround(p.X() * 1000.0)),
                static_cast<int64_t>(std::llround(p.Y() * 1000.0)),
                static_cast<int64_t>(std::llround(p.Z() * 1000.0))
            };
            auto [it, ins] = vmap.emplace(k, static_cast<int>(weldedPts.size()));
            if (ins) {
                weldedPts.push_back(p);
            }
            weldedId[static_cast<size_t>(i)] = it->second;
        }
    }

    struct EdgeRec {
        gp_Vec n1;
        int count = 0;
        bool sharp = false;
    };
    std::unordered_map<uint64_t, EdgeRec> edgeMap;
    edgeMap.reserve(static_cast<size_t>(std::min(nTris * 2, 400000)));

    auto makeEdgeKey = [](int a, int b) -> uint64_t {
        uint32_t lo = static_cast<uint32_t>(std::min(a, b));
        uint32_t hi = static_cast<uint32_t>(std::max(a, b));
        return (static_cast<uint64_t>(lo) << 32) | static_cast<uint64_t>(hi);
    };

    for (int t = 1; t <= nTris; ++t) {
        int i1 = 0, i2 = 0, i3 = 0;
        tri->Triangle(t).Get(i1, i2, i3);
        const int w1 = weldedId[static_cast<size_t>(i1)];
        const int w2 = weldedId[static_cast<size_t>(i2)];
        const int w3 = weldedId[static_cast<size_t>(i3)];
        if (w1 == w2 || w2 == w3 || w3 == w1) continue;

        const gp_Vec e1(weldedPts[static_cast<size_t>(w1)], weldedPts[static_cast<size_t>(w2)]);
        const gp_Vec e2(weldedPts[static_cast<size_t>(w1)], weldedPts[static_cast<size_t>(w3)]);
        gp_Vec n = e1.Crossed(e2);
        const double mag = n.Magnitude();
        if (mag < 1e-12) continue;
        n /= mag;

        const int pairs[3][2] = {{w1, w2}, {w2, w3}, {w3, w1}};
        for (const auto& pr : pairs) {
            const uint64_t key = makeEdgeKey(pr[0], pr[1]);
            auto& rec = edgeMap[key];
            if (rec.count == 0) {
                rec.n1 = n;
                rec.count = 1;
            } else {
                ++rec.count;
                if (rec.n1.Dot(n) < cosThresh) {
                    rec.sharp = true;
                }
            }
        }
    }

    TopoDS_Compound comp;
    builder.MakeCompound(comp);
    builder.Add(comp, face);

    // Cap crease edge count on ultra-dense scanned meshes to keep rendering snappy
    constexpr size_t kMaxCreaseEdges = 60000;
    size_t addedEdges = 0;
    for (const auto& kv : edgeMap) {
        if (addedEdges >= kMaxCreaseEdges) break;
        const EdgeRec& rec = kv.second;
        if (rec.count == 1 || rec.sharp) {
            const int a = static_cast<int>(kv.first >> 32);
            const int b = static_cast<int>(kv.first & 0xFFFFFFFFu);
            const gp_Pnt& pa = weldedPts[static_cast<size_t>(a)];
            const gp_Pnt& pb = weldedPts[static_cast<size_t>(b)];
            if (pa.Distance(pb) > 1e-5) {
                BRepBuilderAPI_MakeEdge me(pa, pb);
                if (me.IsDone()) {
                    builder.Add(comp, me.Edge());
                    ++addedEdges;
                }
            }
        }
    }

    return comp;
}

TopoDS_Shape BuildOcctShapeFromMeshPart(
    const MeshPartData& part,
    double creaseAngleDeg)
{
    if (part.vertices.size() < 3 || part.triangles.empty()) {
        return TopoDS_Shape();
    }
    const int nV = static_cast<int>(part.vertices.size());
    const int nT = static_cast<int>(part.triangles.size());
    Handle(Poly_Triangulation) tri = new Poly_Triangulation(nV, nT, Standard_False);
    for (int i = 0; i < nV; ++i) {
        const auto& v = part.vertices[static_cast<size_t>(i)];
        tri->SetNode(i + 1, gp_Pnt(v.x, v.y, v.z));
    }
    for (int i = 0; i < nT; ++i) {
        const auto& t = part.triangles[static_cast<size_t>(i)];
        tri->SetTriangle(i + 1, Poly_Triangle(
            static_cast<Standard_Integer>(t.v1 + 1),
            static_cast<Standard_Integer>(t.v2 + 1),
            static_cast<Standard_Integer>(t.v3 + 1)));
    }
    return BuildOcctShapeFromTriangulation(tri, creaseAngleDeg);
}

#endif // !IDLV_HEADLESS_TEST

} // namespace idlv
