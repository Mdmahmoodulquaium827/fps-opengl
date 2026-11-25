cmake_minimum_required(VERSION 3.20)

project(fps_shooting C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXE_LINKER_FLAGS "-static -static-libgcc -static-libstdc++")

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_executable(
    fps_shooting
    ${GAME_SOURCES}
    external/glad/src/glad.c
)

set_target_properties(fps_shooting PROPERTIES OUTPUT_NAME "fps shooting")

target_include_directories(
    fps_shooting
    PRIVATE
    src
    external/glad/include
    external/stb
)

find_package(glm REQUIRED)
find_library(GLFW_LIB NAMES libglfw3.a glfw3 PATHS "C:/msys64/ucrt64/lib")

target_link_libraries(
    fps_shooting
    PRIVATE
    ${GLFW_LIB}
    glm::glm
    opengl32
    gdi32
    user32
    kernel32
    shell32
)
