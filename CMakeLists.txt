cmake_minimum_required(VERSION 3.28)

project(VisionWorld VERSION 0.1.0 LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(CMAKE_CROSSCOMPILING)
    option(VW_BUILD_TESTS "Build the test suite" OFF)
else()
    option(VW_BUILD_TESTS "Build the test suite" ON)
endif()

include(CompilerOptions)
include(libraries/flatbuffers)
include(FlatBufferSchemas)

if(VW_BUILD_TESTS)
    enable_testing()
    include(libraries/googletest)
    add_subdirectory(tools/structure)
endif()

add_subdirectory(schemas)
add_subdirectory(projects/VWShared)

# The server runs on Linux and macOS, the client only on Apple Vision Pro.
if(CMAKE_SYSTEM_NAME STREQUAL "visionOS")
    add_subdirectory(projects/VWClient)
else()
    add_subdirectory(projects/VWServer)
endif()
