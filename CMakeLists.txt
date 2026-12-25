# 1. Specify the minimum CMake version required
cmake_minimum_required(VERSION 3.20)

# 2. Define the project name, version, and language
project(TinyRenderer VERSION 1.0.0 LANGUAGES CXX)

# 3. Set the C++ standard C++23 bcoz of Println ;-)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# # 4. Create the executable target and list its source files
# add_executable(${PROJECT_NAME}
#     src/main.cpp
#     src/FrameBuffer.cpp
#     src/PPMFile.cpp
# )

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()


set(OUTPUT_DIR "${CMAKE_SOURCE_DIR}/out")
file(MAKE_DIRECTORY ${OUTPUT_DIR})

# Code shared by the renderer and the tests
add_library(TinyRendererCore STATIC
    src/FrameBuffer.cpp
    src/PPMFile.cpp
)
target_include_directories(TinyRendererCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/include)
target_compile_options(TinyRendererCore PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

# Renderer
add_executable(TinyRenderer src/main.cpp)
target_link_libraries(TinyRenderer PRIVATE TinyRendererCore)
target_compile_definitions(TinyRenderer PRIVATE OUTPUT_DIR="${OUTPUT_DIR}")

# Tests
add_executable(TinyRendererTests tests/tests.cpp)
target_compile_definitions(TinyRendererTests PRIVATE OUTPUT_DIR="${OUTPUT_DIR}")
target_link_libraries(TinyRendererTests PRIVATE TinyRendererCore)

# Let CMake run them: `ctest --test-dir build`
enable_testing()
add_test(NAME all COMMAND TinyRendererTests)