cmake_minimum_required(VERSION 3.20)

project(fps_game_v2 C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_executable(
    fps-game-v2
    ${GAME_SOURCES}
    external/glad/src/glad.c
)

target_include_directories(
    fps-game-v2
    PRIVATE
    src
    external/glad/include
)

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

target_link_libraries(
    fps-game-v2
    PRIVATE
    glfw
    glm::glm
    opengl32
)