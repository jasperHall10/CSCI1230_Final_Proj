cmake_minimum_required(VERSION 3.16)

# Sets project name
project(projects_realtime LANGUAGES CXX C)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Sets C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specifies required Qt components
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Gui)
find_package(Qt6 REQUIRED COMPONENTS OpenGL)
find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)
find_package(Qt6 REQUIRED COMPONENTS Xml)

# Allows you to include files from within those directories, without prefixing their filepaths
include_directories(src)

# Specifies .cpp and .h files to be passed to the compiler
add_executable(${PROJECT_NAME}
    src/main.cpp

    src/realtime.cpp
    src/mainwindow.cpp
    src/settings.cpp
    src/utils/scenefilereader.cpp
    src/utils/sceneparser.cpp

    src/mainwindow.h
    src/realtime.h
    src/settings.h
    src/utils/scenedata.h
    src/utils/scenefilereader.h
    src/utils/sceneparser.h
    src/utils/shaderloader.h
    src/utils/aspectratiowidget/aspectratiowidget.hpp
    src/shapes/shape.h src/shapes/shape.cpp
    src/shapes/cone.h src/shapes/cone.cpp
    src/shapes/cube.h src/shapes/cube.cpp
    src/shapes/sphere.h src/shapes/sphere.cpp
    src/shapes/cylinder.h src/shapes/cylinder.cpp
    src/camera.h src/camera.cpp
    src/lsystem.h src/lsystem.cpp
    src/crepuscular.h src/crepuscular.cpp
    src/dof.h src/dof.cpp
    src/framebuffer.h src/framebuffer.cpp
    src/texture.h src/texture.cpp
    src/camerapath.h src/camerapath.cpp
    src/featurecontrols.h

    src/colorgrading/colorgrade.cpp
    src/colorgrading/colorgrade.h
    src/colorgrading/colorgradingeffect.cpp
    src/colorgrading/colorgradingeffect.h

    src/fog/fogeffect.cpp
    src/fog/fogeffect.h

    src/depthbuffer/scenedepthbuffer.cpp
    src/depthbuffer/scenedepthbuffer.h

    src/postprocess/postprocesseffect.cpp
    src/postprocess/postprocesseffect.h
    src/postprocess/postprocesspipeline.cpp
    src/postprocess/postprocesspipeline.h
    src/objloader.h
)

# GLM: this creates its library and allows you to `#include "glm/..."`
add_subdirectory(glm)

# GLEW: this creates its library and allows you to `#include "GL/glew.h"`
add_library(StaticGLEW STATIC glew/src/glew.c
)
include_directories(${PROJECT_NAME} PRIVATE glew/include)

# Specifies libraries to be linked (Qt components, glew, etc)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt::Core
    Qt::Gui
    Qt::OpenGL
    Qt::OpenGLWidgets
    Qt::Xml
    StaticGLEW
)

# Specifies other files
qt6_add_resources(${PROJECT_NAME} "Resources"
    PREFIX
        "/"
    FILES
            resources/shaders/default.frag
            resources/shaders/default.vert

            resources/shaders/rain.frag
            resources/shaders/rain.vert
            resources/images/raindrop.png

            resources/shaders/black.frag
            resources/shaders/composite.frag
            resources/shaders/dof.frag
            resources/shaders/glow.frag
            resources/shaders/ray.frag
            resources/shaders/tex.vert

            resources/shaders/postprocess/colorgrading.frag
            resources/shaders/postprocess/copy.frag
            resources/shaders/postprocess/depthview.frag
            resources/shaders/postprocess/fog.frag
            resources/shaders/postprocess/invert.frag
            resources/shaders/postprocess/screen.vert

            resources/models/Gravestone.obj

            resources/textures/stone_big_color.png
            resources/textures/stone_big_height.png
            resources/textures/stone_color.png
            resources/textures/stone_height.png
            resources/textures/rock030_color.png
            resources/textures/rock030_height.png
            resources/textures/rock034_color.png
            resources/textures/rock034_height.png
            resources/textures/ground048_color.png
            resources/textures/ground048_height.png

            resources/shaders/grave.frag
            resources/shaders/grave.vert

            resources/textures/bark.png
            resources/textures/leaf.png
)

# GLEW: this provides support for Windows (including 64-bit)
if (WIN32)
  add_compile_definitions(GLEW_STATIC)
  target_link_libraries(${PROJECT_NAME} PRIVATE
    opengl32
    glu32
  )
endif()

# Set this flag to silence warnings on Windows
if (MSVC OR MSYS OR MINGW)
  set(CMAKE_CXX_FLAGS "-Wno-volatile")
endif()
# Set this flag to silence warnings on MacOS
if (APPLE)
  set(CMAKE_CXX_FLAGS "-Wno-deprecated-volatile")
endif()
