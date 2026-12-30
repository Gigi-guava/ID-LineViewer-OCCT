#pragma once

#include <string>

namespace idlv {

struct UserPreferences {
    bool lineArtMode = true;
    float outerWidth = 4.2f;
    float innerWidth = 1.0f;
    int outerStyle = 0;        // OuterLineStyle
    bool showStepColors = true;
    bool enableShading = true;
    bool usePerspective = false;
    int bgPreset = 0;          // ViewportBgPreset
    bool transparentExport = false;
    bool pureLineArtExport = false;

    // Window & panel layout persistence (restored safely with multi-monitor clamping)
    bool hasWindowRect = false;
    int winX = 0;
    int winY = 0;
    int winW = 1400;
    int winH = 880;
    bool winMaximized = false;
    bool showPartsPanel = false;
    int partsPanelLogicalW = 300;
};

// Resolves the user-facing root launcher (..\ID_LineViewer.exe if present, else current EXE)
std::wstring ResolveLauncherExePath();

// Checks whether HKCU double-click file associations for STEP/IGES/STL/3MF are registered
bool IsFileAssocRegistered();

// Registers .stp / .step / .igs / .iges / .stl / .3mf under HKCU\Software\Classes (no admin/UAC required!)
bool RegisterFileAssociations(std::wstring& outError);

// Cleanly removes ID LineViewer's HKCU file associations
bool UnregisterFileAssociations(std::wstring& outError);

// Persists and restores user display/export preferences under HKCU\Software\IDLineViewer
bool LoadUserPreferences(UserPreferences& prefs);
void SaveUserPreferences(const UserPreferences& prefs);

} // namespace idlv
