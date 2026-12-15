cmake_minimum_required(VERSION 3.20)
project(ID_LineViewer_OCCT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCASCADE REQUIRED)

add_executable(ID_LineViewer_OCCT WIN32
    src/main.cpp
)

target_include_directories(ID_LineViewer_OCCT PRIVATE
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_libraries(ID_LineViewer_OCCT PRIVATE
    TKernel
    TKMath
    TKG2d
    TKG3d
    TKGeomBase
    TKBRep
    TKGeomAlgo
    TKTopAlgo
    TKMesh
    TKService
    TKV3d
    TKOpenGl
    TKSTEP
    TKSTEPBase
    TKSTEPAttr
    TKSTEP209
    TKXSBase
    TKHLR
    comdlg32
    comctl32
)
