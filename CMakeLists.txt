cmake_minimum_required(VERSION 3.20)
project(ID_LineViewer_OCCT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCASCADE REQUIRED)

add_executable(ID_LineViewer_Core WIN32
    src/main.cpp
    assets/app.rc
)

target_compile_options(ID_LineViewer_Core PRIVATE /utf-8)
target_link_options(ID_LineViewer_Core PRIVATE /STACK:16777216)

target_include_directories(ID_LineViewer_Core PRIVATE
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_directories(ID_LineViewer_Core PRIVATE
    ${OpenCASCADE_LIBRARY_DIR}
)

target_link_libraries(ID_LineViewer_Core PRIVATE
    ${OpenCASCADE_LIBRARIES}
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
