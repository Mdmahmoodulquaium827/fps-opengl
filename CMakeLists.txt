cmake_minimum_required(VERSION 3.20)

project(fps_shooting C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MINGW)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -s")
    set(CMAKE_C_FLAGS_RELEASE "-O3 -DNDEBUG -s")
endif()

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp)

set(APP_RESOURCES "")
if(WIN32)
    enable_language(RC)
    set(APP_RESOURCES src/app.rc)
endif()

add_executable(
    fps_shooting
    WIN32
    ${GAME_SOURCES}
    external/glad/src/glad.c
    ${APP_RESOURCES}
)

set_target_properties(fps_shooting PROPERTIES OUTPUT_NAME "fps shooting")

target_include_directories(
    fps_shooting
    PRIVATE
    src
    external/glad/include
    external/stb
)

find_package(glm QUIET)
find_library(GLFW_LIB
    NAMES libglfw3.a glfw3
    PATHS
        "C:/msys64/ucrt64/lib"
        "C:/msys64/mingw64/lib"
)

if(NOT GLFW_LIB)
    find_package(glfw3 REQUIRED)
    set(GLFW_LIB glfw)
endif()

target_link_libraries(
    fps_shooting
    PRIVATE
    ${GLFW_LIB}
    $<$<TARGET_EXISTS:glm::glm>:glm::glm>
)

if(WIN32)
    target_link_libraries(
        fps_shooting
        PRIVATE
        opengl32
        gdi32
        user32
        kernel32
        shell32
        winmm
    )
endif()
