#include "file_assoc.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <filesystem>
#include <iterator>

namespace idlv {

static constexpr const wchar_t* kProgId = L"IDLineViewer.3DModel";
static constexpr const wchar_t* kAppKey = L"Software\\IDLineViewer";
static constexpr const wchar_t* kSupportedExts[] = {
    L".stp", L".step", L".igs", L".iges", L".stl", L".3mf"
};

static bool RegSetString(HKEY root, const std::wstring& subKey, const wchar_t* valueName, const std::wstring& data) {
    HKEY hKey = nullptr;
    LONG rc = RegCreateKeyExW(root, subKey.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr);
    if (rc != ERROR_SUCCESS || !hKey) return false;
    const DWORD bytes = static_cast<DWORD>((data.size() + 1) * sizeof(wchar_t));
    rc = RegSetValueExW(hKey, valueName, 0, REG_SZ, reinterpret_cast<const BYTE*>(data.c_str()), bytes);
    RegCloseKey(hKey);
    return rc == ERROR_SUCCESS;
}

static bool RegGetString(HKEY root, const std::wstring& subKey, const wchar_t* valueName, std::wstring& outData) {
    outData.clear();
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS || !hKey) return false;
    DWORD type = 0, bytes = 0;
    if (RegQueryValueExW(hKey, valueName, nullptr, &type, nullptr, &bytes) != ERROR_SUCCESS ||
        (type != REG_SZ && type != REG_EXPAND_SZ) || bytes < sizeof(wchar_t)) {
        RegCloseKey(hKey);
        return false;
    }
    std::wstring buf(bytes / sizeof(wchar_t), L'\0');
    LONG rc = RegQueryValueExW(hKey, valueName, nullptr, &type, reinterpret_cast<BYTE*>(&buf[0]), &bytes);
    RegCloseKey(hKey);
    if (rc != ERROR_SUCCESS) return false;
    while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
    outData = std::move(buf);
    return true;
}

static void RegSetDword(HKEY hKey, const wchar_t* name, DWORD val) {
    RegSetValueExW(hKey, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&val), sizeof(DWORD));
}

static bool RegGetDword(HKEY hKey, const wchar_t* name, DWORD& outVal) {
    DWORD type = 0, sz = sizeof(DWORD);
    return RegQueryValueExW(hKey, name, nullptr, &type, reinterpret_cast<BYTE*>(&outVal), &sz) == ERROR_SUCCESS &&
           type == REG_DWORD;
}

std::wstring ResolveLauncherExePath() {
    wchar_t buf[MAX_PATH * 4] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    if (len == 0 || len >= std::size(buf)) return L"";

    std::filesystem::path cur(std::wstring(buf, len));
    // If running as <folder>\lib\ID_LineViewer_Core.exe, prefer clean <folder>\ID_LineViewer.exe!
    std::error_code ec;
    std::filesystem::path parentLauncher = cur.parent_path().parent_path() / L"ID_LineViewer.exe";
    if (std::filesystem::exists(parentLauncher, ec)) {
        return parentLauncher.wstring();
    }
    return cur.wstring();
}

bool IsFileAssocRegistered() {
    std::wstring cmd;
    if (!RegGetString(HKEY_CURRENT_USER,
                      std::wstring(L"Software\\Classes\\") + kProgId + L"\\shell\\open\\command",
                      nullptr, cmd)) {
        return false;
    }
    const std::wstring exePath = ResolveLauncherExePath();
    if (exePath.empty()) return !cmd.empty();

    auto toLow = [](wchar_t c) -> wchar_t { return static_cast<wchar_t>(std::towlower(c)); };
    std::wstring cmdLow = cmd, exeLow = exePath;
    std::transform(cmdLow.begin(), cmdLow.end(), cmdLow.begin(), toLow);
    std::transform(exeLow.begin(), exeLow.end(), exeLow.begin(), toLow);
    return cmdLow.find(exeLow) != std::wstring::npos;
}

bool RegisterFileAssociations(std::wstring& outError) {
    outError.clear();
    const std::wstring exePath = ResolveLauncherExePath();
    if (exePath.empty()) {
        outError = L"無法取得 ID_LineViewer.exe 路徑。";
        return false;
    }

    const std::wstring openCmd = L"\"" + exePath + L"\" \"%1\"";
    const std::wstring iconVal = L"\"" + exePath + L"\",0";
    const std::wstring progRoot = std::wstring(L"Software\\Classes\\") + kProgId;

    bool ok = true;
    ok &= RegSetString(HKEY_CURRENT_USER, progRoot, nullptr, L"ID LineViewer 3D Model");
    ok &= RegSetString(HKEY_CURRENT_USER, progRoot + L"\\DefaultIcon", nullptr, iconVal);
    ok &= RegSetString(HKEY_CURRENT_USER, progRoot + L"\\shell\\open", nullptr, L"以 ID LineViewer 開啟");
    ok &= RegSetString(HKEY_CURRENT_USER, progRoot + L"\\shell\\open\\command", nullptr, openCmd);

    // Also register under Applications\ID_LineViewer.exe so Windows "開啟檔案 (Open With)" always shows it!
    const std::wstring appRegRoot = L"Software\\Classes\\Applications\\ID_LineViewer.exe";
    RegSetString(HKEY_CURRENT_USER, appRegRoot, L"FriendlyAppName", L"ID LineViewer (3D 線稿檢視器)");
    RegSetString(HKEY_CURRENT_USER, appRegRoot + L"\\DefaultIcon", nullptr, iconVal);
    RegSetString(HKEY_CURRENT_USER, appRegRoot + L"\\shell\\open\\command", nullptr, openCmd);

    for (const wchar_t* ext : kSupportedExts) {
        const std::wstring extRoot = std::wstring(L"Software\\Classes\\") + ext;
        ok &= RegSetString(HKEY_CURRENT_USER, extRoot, nullptr, kProgId);
        RegSetString(HKEY_CURRENT_USER, extRoot + L"\\OpenWithProgids", kProgId, L"");
        RegSetString(HKEY_CURRENT_USER, appRegRoot + L"\\SupportedTypes", ext, L"");
    }

    if (!ok) {
        outError = L"寫入 Windows 使用者登錄檔失敗，請確認安全性軟體未封鎖登錄檔存取。";
        return false;
    }

    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return true;
}

bool UnregisterFileAssociations(std::wstring& outError) {
    outError.clear();
    const std::wstring progRoot = std::wstring(L"Software\\Classes\\") + kProgId;
    RegDeleteTreeW(HKEY_CURRENT_USER, progRoot.c_str());
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Classes\\Applications\\ID_LineViewer.exe");

    for (const wchar_t* ext : kSupportedExts) {
        const std::wstring extRoot = std::wstring(L"Software\\Classes\\") + ext;
        std::wstring curDefault;
        if (RegGetString(HKEY_CURRENT_USER, extRoot, nullptr, curDefault) && curDefault == kProgId) {
            HKEY hKey = nullptr;
            if (RegOpenKeyExW(HKEY_CURRENT_USER, extRoot.c_str(), 0, KEY_WRITE, &hKey) == ERROR_SUCCESS && hKey) {
                RegDeleteValueW(hKey, nullptr);
                RegCloseKey(hKey);
            }
        }
        HKEY hOw = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, (extRoot + L"\\OpenWithProgids").c_str(), 0, KEY_WRITE, &hOw) == ERROR_SUCCESS && hOw) {
            RegDeleteValueW(hOw, kProgId);
            RegCloseKey(hOw);
        }
    }

    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return true;
}

bool LoadUserPreferences(UserPreferences& prefs) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kAppKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS || !hKey) {
        return false;
    }
    DWORD v = 0;
    if (RegGetDword(hKey, L"LineArtMode", v))       prefs.lineArtMode = (v != 0);
    if (RegGetDword(hKey, L"OuterWidthX100", v))    prefs.outerWidth = std::clamp(static_cast<float>(v) / 100.0f, 0.0f, 12.0f);
    if (RegGetDword(hKey, L"InnerWidthX100", v))    prefs.innerWidth = std::clamp(static_cast<float>(v) / 100.0f, 0.0f, 5.0f);
    if (RegGetDword(hKey, L"OuterStyle", v))        prefs.outerStyle = std::clamp(static_cast<int>(v), 0, 3);
    if (RegGetDword(hKey, L"ShowStepColors", v))    prefs.showStepColors = (v != 0);
    if (RegGetDword(hKey, L"EnableShading", v))     prefs.enableShading = (v != 0);
    if (RegGetDword(hKey, L"UsePerspective", v))    prefs.usePerspective = (v != 0);
    if (RegGetDword(hKey, L"BgPreset", v))          prefs.bgPreset = std::clamp(static_cast<int>(v), 0, 4);
    if (RegGetDword(hKey, L"TransparentExport", v)) prefs.transparentExport = (v != 0);
    if (RegGetDword(hKey, L"PureLineArtExport", v)) prefs.pureLineArtExport = (v != 0);

    DWORD wx = 0, wy = 0, ww = 0, wh = 0;
    if (RegGetDword(hKey, L"WinX", wx) && RegGetDword(hKey, L"WinY", wy) &&
        RegGetDword(hKey, L"WinW", ww) && RegGetDword(hKey, L"WinH", wh)) {
        const int w = static_cast<int>(static_cast<int32_t>(ww));
        const int h = static_cast<int>(static_cast<int32_t>(wh));
        if (w >= 640 && h >= 420 && w <= 16384 && h <= 16384) {
            prefs.hasWindowRect = true;
            prefs.winX = static_cast<int>(static_cast<int32_t>(wx));
            prefs.winY = static_cast<int>(static_cast<int32_t>(wy));
            prefs.winW = w;
            prefs.winH = h;
        }
    }
    if (RegGetDword(hKey, L"WinMaximized", v))      prefs.winMaximized = (v != 0);
    if (RegGetDword(hKey, L"ShowPartsPanel", v))    prefs.showPartsPanel = (v != 0);
    if (RegGetDword(hKey, L"PartsPanelLogicalW", v)) {
        prefs.partsPanelLogicalW = std::clamp(static_cast<int>(v), 220, 520);
    }

    RegCloseKey(hKey);
    return true;
}

void SaveUserPreferences(const UserPreferences& prefs) {
    HKEY hKey = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kAppKey, 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS || !hKey) {
        return;
    }
    RegSetDword(hKey, L"LineArtMode",       prefs.lineArtMode ? 1u : 0u);
    RegSetDword(hKey, L"OuterWidthX100",    static_cast<DWORD>(std::lround(std::clamp(prefs.outerWidth, 0.0f, 12.0f) * 100.0f)));
    RegSetDword(hKey, L"InnerWidthX100",    static_cast<DWORD>(std::lround(std::clamp(prefs.innerWidth, 0.0f, 5.0f) * 100.0f)));
    RegSetDword(hKey, L"OuterStyle",        static_cast<DWORD>(std::clamp(prefs.outerStyle, 0, 3)));
    RegSetDword(hKey, L"ShowStepColors",    prefs.showStepColors ? 1u : 0u);
    RegSetDword(hKey, L"EnableShading",     prefs.enableShading ? 1u : 0u);
    RegSetDword(hKey, L"UsePerspective",    prefs.usePerspective ? 1u : 0u);
    RegSetDword(hKey, L"BgPreset",          static_cast<DWORD>(std::clamp(prefs.bgPreset, 0, 4)));
    RegSetDword(hKey, L"TransparentExport", prefs.transparentExport ? 1u : 0u);
    RegSetDword(hKey, L"PureLineArtExport", prefs.pureLineArtExport ? 1u : 0u);

    if (prefs.hasWindowRect && prefs.winW >= 640 && prefs.winH >= 420) {
        RegSetDword(hKey, L"WinX", static_cast<DWORD>(static_cast<int32_t>(prefs.winX)));
        RegSetDword(hKey, L"WinY", static_cast<DWORD>(static_cast<int32_t>(prefs.winY)));
        RegSetDword(hKey, L"WinW", static_cast<DWORD>(static_cast<int32_t>(prefs.winW)));
        RegSetDword(hKey, L"WinH", static_cast<DWORD>(static_cast<int32_t>(prefs.winH)));
    }
    RegSetDword(hKey, L"WinMaximized",       prefs.winMaximized ? 1u : 0u);
    RegSetDword(hKey, L"ShowPartsPanel",     prefs.showPartsPanel ? 1u : 0u);
    RegSetDword(hKey, L"PartsPanelLogicalW", static_cast<DWORD>(std::clamp(prefs.partsPanelLogicalW, 220, 520)));

    RegCloseKey(hKey);
}

} // namespace idlv

#else

namespace idlv {
std::wstring ResolveLauncherExePath() { return L""; }
bool IsFileAssocRegistered() { return false; }
bool RegisterFileAssociations(std::wstring&) { return false; }
bool UnregisterFileAssociations(std::wstring&) { return false; }
bool LoadUserPreferences(UserPreferences&) { return false; }
void SaveUserPreferences(const UserPreferences&) {}
} // namespace idlv

#endif
