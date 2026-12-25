# 1. Specify the minimum CMake version required
cmake_minimum_required(VERSION 3.20)

# 2. Define the project name, version, and language
project(TinyRenderer VERSION 1.0.0 LANGUAGES CXX)

# 3. Set the C++ standard C++23 bcoz of Println ;-)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 4. Create the executable target and list its source files
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/FrameBuffer.cpp
    src/PPMFile.cpp
)

# 5. Specify header file directories for this target
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/include
)

# 6. Enable compiler warnings
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)


if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()


set(OUTPUT_DIR "${CMAKE_SOURCE_DIR}/out")
file(MAKE_DIRECTORY ${OUTPUT_DIR})
target_compile_definitions(${PROJECT_NAME} PRIVATE OUTPUT_DIR="${OUTPUT_DIR}")
