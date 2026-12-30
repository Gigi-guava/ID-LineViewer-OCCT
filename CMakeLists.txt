cmake_minimum_required(VERSION 3.20)
project(ID_LineViewer_OCCT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCASCADE REQUIRED)
find_package(ZLIB REQUIRED)

add_executable(ID_LineViewer_Core WIN32
    src/main.cpp
    src/lineart_engine.cpp
    src/measure_engine.cpp
    src/model_loader.cpp
    src/model_tree.cpp
    src/ui_panels.cpp
    src/vector_export.cpp
    src/mesh_3mf.cpp
    src/file_assoc.cpp
    assets/app.rc
)

target_compile_options(ID_LineViewer_Core PRIVATE /utf-8)
target_link_options(ID_LineViewer_Core PRIVATE /STACK:16777216)

target_include_directories(ID_LineViewer_Core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_directories(ID_LineViewer_Core PRIVATE
    ${OpenCASCADE_LIBRARY_DIR}
)

target_link_libraries(ID_LineViewer_Core PRIVATE
    ${OpenCASCADE_LIBRARIES}
    ZLIB::ZLIB
    advapi32
    comdlg32
    comctl32
    windowscodecs
    ole32
    shell32
    gdiplus
)

# Clean root launcher EXE (only depends on standard Windows kernel32/user32)
add_executable(ID_LineViewer WIN32
    src/launcher.cpp
    assets/app.rc
)
target_compile_options(ID_LineViewer PRIVATE /utf-8)
target_link_options(ID_LineViewer PRIVATE /ENTRY:wWinMainCRTStartup)

# Headless C++17 unit tests for pure-C++ Vector Export (SVG/PDF/DXF) & 3MF ZIP/XML parser
add_executable(ID_LineViewer_Tests
    tests/unit_tests.cpp
    src/vector_export.cpp
    src/mesh_3mf.cpp
)
target_compile_definitions(ID_LineViewer_Tests PRIVATE IDLV_HEADLESS_TEST)
if(MSVC)
    target_compile_options(ID_LineViewer_Tests PRIVATE /utf-8 /W4)
else()
    target_compile_options(ID_LineViewer_Tests PRIVATE -Wall -Wextra -Werror)
endif()
target_include_directories(ID_LineViewer_Tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(ID_LineViewer_Tests PRIVATE
    ZLIB::ZLIB
)
