cmake_minimum_required(VERSION 3.16)
project(OpenEasyCad VERSION 1.0.0 LANGUAGES CXX)

# ============================================================================
# Configuration C++ et Qt6
# ============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ============================================================================
# Découverte des dépendances
# ============================================================================

# Qt6
find_package(Qt6 COMPONENTS Widgets Gui OpenGLWidgets Core REQUIRED)

# OpenCASCADE
find_package(OpenCASCADE REQUIRED)

# OpenGL et X11
find_package(OpenGL REQUIRED)
find_package(X11 REQUIRED)
find_package(Freetype REQUIRED)

# ============================================================================
# Messages de configuration
# ============================================================================
message(STATUS "Qt6 version: ${Qt6_VERSION}")
message(STATUS "OpenCASCADE version: ${OpenCASCADE_VERSION}")
message(STATUS "OpenCASCADE include dir: ${OpenCASCADE_INCLUDE_DIR}")

# ============================================================================
# Sources
# ============================================================================
set(SOURCES
    src/main.cpp
    src/app/MainWindow.cpp
    src/app/Application.cpp
    src/viewer/OcctWindow.cpp
    src/viewer/OcctViewer.cpp
    src/viewer/OcctGLWidget.cpp
    src/viewer/ViewerController.cpp
    src/modeling/SnapEngine.cpp
    src/modeling/PushPullTool.cpp
    src/modeling/BooleanOps.cpp
    src/sketch/SketchPlane.cpp
    src/sketch/SketchTool.cpp
    src/sketch/LineTool.cpp
    src/sketch/RectangleTool.cpp
    src/sketch/CircleTool.cpp
    src/ui/ToolPanel.cpp
    src/ui/StatusBar.cpp
)

set(HEADERS
    src/app/MainWindow.h
    src/app/Application.h
    src/viewer/OcctWindow.h
    src/viewer/OcctViewer.h
    src/viewer/OcctGLWidget.h
    src/viewer/ViewerController.h
    src/modeling/SnapEngine.h
    src/modeling/PushPullTool.h
    src/modeling/BooleanOps.h
    src/sketch/SketchPlane.h
    src/sketch/SketchTool.h
    src/sketch/LineTool.h
    src/sketch/RectangleTool.h
    src/sketch/CircleTool.h
    src/ui/ToolPanel.h
    src/ui/StatusBar.h
)

set(RESOURCES
    resources/resources.qrc
)

# ============================================================================
# Exécutable
# ============================================================================
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${OpenCASCADE_INCLUDE_DIR}
    ${FREETYPE_INCLUDE_DIRS}
)

# ============================================================================
# Liaison des bibliothèques
# ============================================================================

# Bibliothèques OCCT modulaires
set(OCCT_LIBS
    # Noyau
    TKernel
    TKMath
    # Géométrie et Topologie
    TKG2d
    TKG3d
    TKGeomBase
    TKBRep
    TKGeomAlgo
    TKTopAlgo
    # Primitives et Algorithmes
    TKPrim
    TKBool
    TKFeat
    TKFillet
    TKOffset
    TKShHealing
    # Visualisation
    TKService
    TKV3d
    TKOpenGl
    TKMesh
    TKHLR
    # Data Exchange (STEP/IGES) - OCCT 7.9.3 names
    TKXSBase
    TKDESTEP
    TKDEIGES
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets
    Qt6::Gui
    Qt6::OpenGLWidgets
    Qt6::Core
    ${OCCT_LIBS}
    OpenGL::GL
    X11::X11
    Freetype::Freetype
)

# ============================================================================
# Installation
# ============================================================================
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)
