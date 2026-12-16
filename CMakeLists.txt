cmake_minimum_required(VERSION 3.20)
project(ID_LineViewer_OCCT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCASCADE REQUIRED)

add_executable(ID_LineViewer_OCCT WIN32
    src/main.cpp
    assets/app.rc
)

target_compile_options(ID_LineViewer_OCCT PRIVATE /utf-8)
target_link_options(ID_LineViewer_OCCT PRIVATE /STACK:16777216)

target_include_directories(ID_LineViewer_OCCT PRIVATE
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_directories(ID_LineViewer_OCCT PRIVATE
    ${OpenCASCADE_LIBRARY_DIR}
)

target_link_libraries(ID_LineViewer_OCCT PRIVATE
    ${OpenCASCADE_LIBRARIES}
    comdlg32
    comctl32
    windowscodecs
    ole32
    shell32
    gdiplus
)
