cmake_minimum_required(VERSION 3.16)
project(cs1230final)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

include_directories(src)

add_executable(${PROJECT_NAME}
        src/main.cpp)

find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt6 REQUIRED COMPONENTS OpenGL)
find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)
find_package(Qt6 REQUIRED COMPONENTS Gui)
#find_package(Qt6 REQUIRED COMPONENTS Multimedia)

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
