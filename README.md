# ID LineViewer · 3D 線稿與設計檢視器 (OpenCASCADE)

專為**工業設計師（ID）與機構工程師（ME）**打造的輕量級 Windows 原生 3D CAD 檢視與線稿出圖工具。
以 **C++17 + OpenCASCADE 8.0 + OpenGL + GDI+** 打造，無需開啟龐大的 CAD 軟體，即可秒開組件、轉出提案級粗細變化線稿、匯出真向量圖檔，並以 Creo 直覺手勢即時量測尺寸。

---

## 核心特色

- **多格式 3D 檔案相容與雙擊直接開啟**
  - 支援 **STEP (`.stp` / `.step`)**（完整讀取 XCAF 顏色與組件層級）、**IGES (`.igs` / `.iges`)**、**STL (`.stl`)**（自動銳邊特徵線萃取）與 **3MF (`.3mf`)**（多物件、材質顏色、變換矩陣）。
  - 側邊欄一鍵註冊目前使用者的 Windows 雙擊開檔關聯（無需系統管理員權限）。
  - 自動記憶使用者的視圖、線寬、背景與匯出偏好設定。
- **工業設計級粗細變化線稿引擎**
  - 提供「**線稿模式**」與「**純瀏覽模式**」雙模式自由切換。
  - 外輪廓（Outer）支援 4 種筆觸風格：**綜合透視**、**近粗遠細**、**光影筆觸**、**均勻工程外框**，並可直接點擊數值精確輸入 px。
  - 內建 5 種專業工作區背景（純白、棚拍淺灰、Creo 藍灰、暖灰畫紙、深灰工作區）。
- **高解析 PNG 與真向量線稿匯出（SVG / PDF / DXF）**
  - 高解析點陣匯出支援「去背透明底」與「純線稿無底色」，並支援一鍵複製進剪貼簿（直接貼入 PPT / Figma / Photoshop）。
  - 透過 OpenCASCADE **HLR 隱藏線消除**演算法匯出真向量線稿，自動分離 **外輪廓（`OUTER_SILHOUETTE`）** 與 **內部特徵線（`FEATURE_EDGES`）** 雙圖層：
    - **SVG**：直接匯入 Illustrator / Figma 編輯線寬與上色。
    - **PDF**：純向量簡報與提案列印。
    - **DXF (R12 mm)**：1:1 公釐尺寸直接匯入 AutoCAD / Creo / 雷射切割。
- **Creo 風格互動模型樹與單獨零件透明化**
  - 階層式組件 / 零件樹狀結構、**即時關鍵字搜尋框**、Ctrl / Shift 多選與右鍵快速選單。
  - 支援**單獨零件半透明化（透視外殼看內部機構）**，可從懸浮快捷列、模型樹選取卡、或右鍵選單一鍵切換，完整支援 `Ctrl+Z` / `Ctrl+Y` 復原。
- **Creo 風格精密量測模式**
  - 點選零件開啟尺寸模式（其餘零件自動半透明顯示，且量測途中仍可透過右側模型樹自由隱藏干擾件）。
  - 支援 **距離（點/線/面，按住 Ctrl 選第二參考）**、**半徑/直徑（含圓弧邊、圓柱面、圓錐面與 R 角倒圓曲面曲率反推）**、**長度/面積**、**角度（任意兩平面）** 與 **整體尺寸（L × W × H 包絡框）**。

---

## 操作與快捷鍵（Creo 手勢對齊）

| 操作 / 快捷鍵 | 功能說明 |
| :--- | :--- |
| **滑鼠中鍵拖曳** | 旋轉 3D 視角 |
| **Shift + 滑鼠中鍵** | 平移視角 |
| **滑鼠滾輪** | 縮放視角（與 Creo 方向一致） |
| **左鍵點擊零件** | 選取零件並顯示懸浮快捷列（隱藏 / 獨顯 / 半透明 / 尺寸模式） |
| **Ctrl + 左鍵** | 多選零件；在尺寸模式下用於點選第二個量測目標 |
| **中鍵點擊（尺寸模式）** | 快速清除目前量測標註以量測下一組 |
| **右鍵點擊** | 開啟零件 / 模型樹 / 量測模式專屬快捷選單 |
| **`F`** | 視角置中並縮放至全貌（Fit All） |
| **`Ctrl + Z` / `Ctrl + Y`** | 復原 / 重做（線稿參數、零件隱藏與透明化，不干擾目前視角） |
| **`Ctrl + C`** | 複製目前畫面至剪貼簿 |
| **`Esc`** | 退出尺寸模式 / 取消選取 / 清除模型樹搜尋 |

---

## 專案架構

```text
ID-LineViewer-OCCT/
├── src/
│   ├── main.cpp           # Win32 / GDI+ 介面、OCCT 視窗渲染、模型樹與 Creo 量測引擎
│   ├── vector_export.h/cpp# OCCT HLR 隱藏線向量萃取與純 C++ SVG / PDF / DXF 寫出器
│   ├── mesh_3mf.h/cpp     # 自包含 ZIP (zlib) / 3MF XML 解析與 STL/3MF 銳邊特徵建構器
│   ├── file_assoc.h/cpp   # Windows HKCU 免權限雙擊開檔關聯與偏好設定持久化
│   ├── launcher.cpp       # 根目錄乾淨啟動器（自動轉發命令列參數至 lib/ID_LineViewer_Core.exe）
│   └── cat_sprite.h       # 內嵌像素貓圖示資源
├── tests/
│   └── unit_tests.cpp     # 無頭（Headless）C++17 單元測試（SVG/PDF/DXF 與 3MF 解析驗證）
├── assets/                # Windows 圖示與資源檔
├── CMakeLists.txt         # CMake 建置設定（支援 OpenCASCADE + ZLIB + 測試目標）
├── vcpkg.json             # 依賴宣告（OpenCASCADE）
└── .github/workflows/     # GitHub Actions 自動建置、單元測試與 Release 打包
```

---

## 本機建置與測試

### Windows（MSVC + vcpkg）
```powershell
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-release
cmake --build build --config Release
.\build\Release\ID_LineViewer_Tests.exe
```

### 無頭單元測試（Linux / macOS / CI）
```bash
g++ -std=c++17 -Wall -Wextra -Werror -DIDLV_HEADLESS_TEST -Isrc src/vector_export.cpp src/mesh_3mf.cpp tests/unit_tests.cpp -lz -o /tmp/idlv_tests
/tmp/idlv_tests
```
