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

set(ASSETS_DIR "${CMAKE_SOURCE_DIR}/assets")
set(OUTPUT_DIR "${CMAKE_SOURCE_DIR}/out")
file(MAKE_DIRECTORY ${OUTPUT_DIR})
file(MAKE_DIRECTORY ${OUTPUT_DIR}/tests)




# Code shared by the renderer and the tests
add_library(TinyRendererCore STATIC
    src/FrameBuffer.cpp
    src/Texture.cpp
    src/Mipmap.cpp
)
target_include_directories(TinyRendererCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/include)

# Warning flags shared by every target
add_library(TinyRendererWarnings INTERFACE)
target_compile_options(TinyRendererWarnings INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)



# Renderer
add_executable(TinyRenderer src/main.cpp)
target_compile_definitions(TinyRenderer PRIVATE OUTPUT_DIR="${OUTPUT_DIR}" ASSETS_DIR="${ASSETS_DIR}")

# Showcase video frames (see tools/make_video.py)
add_executable(TinyRendererDemo demo/demo.cpp)
target_compile_definitions(TinyRendererDemo PRIVATE OUTPUT_DIR="${CMAKE_BINARY_DIR}" ASSETS_DIR="${ASSETS_DIR}")
target_link_libraries(TinyRendererDemo PRIVATE TinyRendererCore TinyRendererWarnings)

# Tests
add_executable(TinyRendererTests tests/tests.cpp)
target_compile_definitions(TinyRendererTests PRIVATE OUTPUT_DIR="${OUTPUT_DIR}" ASSETS_DIR="${ASSETS_DIR}")

target_link_libraries(TinyRendererCore PRIVATE TinyRendererWarnings)
target_link_libraries(TinyRenderer PRIVATE TinyRendererCore TinyRendererWarnings)
target_link_libraries(TinyRendererTests PRIVATE TinyRendererCore TinyRendererWarnings)

# Let CMake run them: `ctest --test-dir build`
enable_testing()
add_test(NAME all COMMAND TinyRendererTests)

add_custom_command(TARGET TinyRendererTests POST_BUILD
    COMMAND TinyRendererTests    
    COMMENT "Running TinyRendererTests"    
)

add_dependencies(TinyRenderer TinyRendererTests)