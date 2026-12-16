#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <iterator>
#include <string>

// Tiny native Win32 launcher (with the app's pixel cat icon) that lives cleanly
// at the root of the unzipped folder and starts lib\ID_LineViewer_Core.exe with
// zero console window flash, forwarding any drag-and-drop STEP file arguments.
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR lpCmdLine, int nCmdShow) {
    wchar_t exePath[MAX_PATH * 4] = {};
    DWORD len = GetModuleFileNameW(nullptr, exePath, static_cast<DWORD>(std::size(exePath)));
    if (len == 0 || len >= std::size(exePath)) {
        MessageBoxW(nullptr, L"無法取得程式路徑。", L"ID LineViewer", MB_OK | MB_ICONERROR);
        return 1;
    }

    std::wstring dir(exePath, len);
    size_t slash = dir.find_last_of(L"\\/");
    if (slash != std::wstring::npos) {
        dir.resize(slash);
    }

    std::wstring libDir = dir + L"\\lib";
    std::wstring coreExe = libDir + L"\\ID_LineViewer_Core.exe";

    std::wstring cmdLine = L"\"" + coreExe + L"\"";
    if (lpCmdLine && lpCmdLine[0] != L'\0') {
        cmdLine += L" ";
        cmdLine += lpCmdLine;
    }

    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = static_cast<WORD>(nCmdShow);

    PROCESS_INFORMATION pi = {};
    // Note: CreateProcessW may modify the command line buffer in-place
    std::wstring mutableCmd = cmdLine;
    BOOL ok = CreateProcessW(
        coreExe.c_str(),
        &mutableCmd[0],
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        libDir.c_str(),
        &si,
        &pi);

    if (!ok) {
        std::wstring msg = L"找不到核心程式檔案：\n" + coreExe +
                           L"\n\n請確認解壓縮時有保留 lib 資料夾。";
        MessageBoxW(nullptr, msg.c_str(), L"ID LineViewer 啟動失敗", MB_OK | MB_ICONERROR);
        return 1;
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}
