cmake_minimum_required(VERSION 4.0)
project(final)

set(CMAKE_CXX_STANDARD 20)

add_subdirectory(extern/glfw-3.4)
add_subdirectory(extern/glew-2.3.1/build/cmake)

add_library(lodepng STATIC extern/lodepng/lodepng.cpp)

find_package(OpenGL REQUIRED)

file(GLOB_RECURSE SRC_FILES src/*.cpp)
add_executable(${PROJECT_NAME} ${SRC_FILES})

target_include_directories(${PROJECT_NAME} PRIVATE
        extern/glew-2.3.1/include
        extern/cyCodeBase
        extern/lodepng
)

target_compile_definitions(${PROJECT_NAME} PRIVATE GLEW_STATIC)

target_link_libraries(${PROJECT_NAME}
        glfw
        glew_s
        OpenGL::GL
        lodepng
)