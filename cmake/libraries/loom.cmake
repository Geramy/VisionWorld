# The Loom compiler, as the target loom_compile with the program at VW_LOOM_COMPILE.
# It runs on this Mac also when the app is built for visionOS. It is built once and
# kept outside the build tree; see cmake/loom/build_loom.cmake.
set(VW_LOOM_REPOSITORY https://github.com/Geramy/hrx-system.git CACHE STRING
    "Where to get the Loom compiler, also a local clone")
set(VW_LOOM_COMMIT 523865c7b3a62be2447a5296c2bfe6f03bfd0d7f CACHE STRING
    "Full hash of the commit of the Loom compiler")  # vision-os
set(VW_LOOM_CACHE "$ENV{HOME}/Library/Caches/VisionWorld/loom" CACHE PATH
    "Where the built Loom compiler is kept")

if(NOT CMAKE_HOST_APPLE)
    message(FATAL_ERROR "VW_LOOM needs a Mac")
endif()
find_program(VW_NINJA ninja REQUIRED NO_CMAKE_FIND_ROOT_PATH)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(VW_LOOM_COMPILE "${CMAKE_BINARY_DIR}/loom/${VW_LOOM_COMMIT}/loom-compile")
set(vw_loom_script "${PROJECT_SOURCE_DIR}/cmake/loom/build_loom.cmake")
add_custom_command(
    OUTPUT "${VW_LOOM_COMPILE}"
    # Xcode's variables would make the compiler a program for the headset.
    COMMAND /usr/bin/env -i "HOME=$ENV{HOME}" PATH=/usr/bin:/bin
            "${CMAKE_COMMAND}" "-DREPOSITORY=${VW_LOOM_REPOSITORY}" "-DCOMMIT=${VW_LOOM_COMMIT}"
            "-DCACHE=${VW_LOOM_CACHE}" "-DNINJA=${VW_NINJA}" "-DPYTHON=${Python3_EXECUTABLE}"
            "-DOUTPUT=${VW_LOOM_COMPILE}" -P "${vw_loom_script}"
    DEPENDS "${vw_loom_script}"
    COMMENT "Getting the Loom compiler, about a minute the first time"
    VERBATIM)
add_custom_target(loom_compile DEPENDS "${VW_LOOM_COMPILE}")
