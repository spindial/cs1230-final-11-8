cmake_minimum_required(VERSION 3.16)
project(cs1230final)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Sets C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt6 REQUIRED COMPONENTS OpenGL)
find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)
find_package(Qt6 REQUIRED COMPONENTS Gui)
#find_package(Qt6 REQUIRED COMPONENTS Multimedia)

include_directories(src)

add_executable(${PROJECT_NAME}

    src/main.cpp
    src/realtime.cpp
    src/mainwindow.cpp
    src/settings.cpp
    src/utils/scenefilereader.cpp
    src/utils/sceneparser.cpp

    src/shapes/cylinder.cpp
    src/shapes/cone.cpp
    src/shapes/sphere.cpp
    src/shapes/cube.cpp

    src/utils/debug.h
    src/mainwindow.h
    src/realtime.h
    src/settings.h
    src/utils/scenedata.h
    src/utils/scenefilereader.h
    src/utils/sceneparser.h
    src/utils/shaderloader.h

    src/utils/aspectratiowidget/aspectratiowidget.hpp
    src/camera/camera.h src/camera/camera.cpp
    src/shapes/cylinder.h
    src/shapes/cone.h
    src/shapes/sphere.h
    src/shapes/cube.h
    src/utils/lutloader.cpp
    src/utils/lutloader.h
    src/shapes/meshloader.h src/shapes/meshloader.cpp

)

add_subdirectory(glm)
add_library(StaticGLEW STATIC glew/src/glew.c)
include_directories(${PROJECT_NAME} PRIVATE glew/include)


target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::OpenGL
        Qt::OpenGLWidgets
        Qt::Gui
        StaticGLEW
)

qt6_add_resources(${PROJECT_NAME} "Resources"
    PREFIX
        "/"
    FILES
        resources/shaders/phong/phong.frag
        resources/shaders/phong/phong.vert
        resources/shaders/texture/texture.frag
        resources/shaders/texture/texture.vert
        resources/shaders/particles/particles.frag
        resources/shaders/particles/particles.vert
        resources/shaders/skybox/skybox.frag
        resources/shaders/skybox/skybox.vert

	resources/images/sh_up.png
	resources/images/sh_bk.png
	resources/images/sh_dn.png
	resources/images/sh_ft.png
	resources/images/sh_lf.png
	resources/images/sh_rt.png

	resources/images/posx.jpg
	resources/images/negx.jpg
	resources/images/posy.jpg
	resources/images/negy.jpg
	resources/images/posz.jpg
	resources/images/negz.jpg

)

if (WIN32)
    add_compile_definitions(GLEW_STATIC)
    target_link_libraries(${PROJECT_NAME} PRIVATE
            opengl32
            glu32
    )
endif()

if (MSVC OR MSYS OR MINGW)
    set(CMAKE_CXX_FLAGS "-Wno-volatile")
endif()

if (APPLE)
    set(CMAKE_CXX_FLAGS "-Wno-deprecated-volatile")
endif()
