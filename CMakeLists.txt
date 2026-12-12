cmake_minimum_required(VERSION 3.28)

project(VisionWorld VERSION 0.1.0 LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(CMAKE_CROSSCOMPILING)
    option(VW_BUILD_TESTS "Build the test suite" OFF)
else()
    option(VW_BUILD_TESTS "Build the test suite" ON)
endif()

include(CompilerOptions)
include(libraries/flatbuffers)
include(FlatBufferSchemas)

set(VW_NEXUS_SDK_DIR "" CACHE PATH
    "Where third_party/lemonade-nexus/build.sh left the Nexus SDK. Empty builds without the tunnel")
if(VW_NEXUS_SDK_DIR)
    include(libraries/nexus)
endif()

if(VW_BUILD_TESTS)
    enable_testing()
    include(libraries/googletest)
    add_subdirectory(tools/structure)
endif()

add_subdirectory(schemas)
add_subdirectory(tools/avatar)
add_subdirectory(projects/VWShared)
add_subdirectory(projects/VWClientCore)
if(VW_NEXUS_SDK_DIR)
    add_subdirectory(projects/VWNexusNet)
endif()

# The server runs on Linux and macOS, the client only on Apple Vision Pro.
if(CMAKE_SYSTEM_NAME STREQUAL "visionOS")
    add_subdirectory(projects/VWClient)
else()
    add_subdirectory(projects/VWLand)
    add_subdirectory(projects/VWServer)
    add_subdirectory(projects/VWBot)
    if(VW_BUILD_TESTS)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        add_subdirectory(tools/headless)
    endif()
endif()
