# Puts the Loom compiler at OUTPUT. Builds it from COMMIT of REPOSITORY the first
# time and keeps the program below CACHE, for all build trees.
#
#   cmake -DREPOSITORY= -DCOMMIT= -DCACHE= -DNINJA= -DPYTHON= -DOUTPUT= -P build_loom.cmake
cmake_minimum_required(VERSION 3.28)

string(LENGTH "${COMMIT}" length)
if(NOT COMMIT MATCHES "^[0-9a-f]+$" OR NOT length EQUAL 40)
    message(FATAL_ERROR "VW_LOOM_COMMIT must be the full hash of a commit, not '${COMMIT}'")
endif()
set(kept "${CACHE}/${COMMIT}/loom-compile")
set(work "${CACHE}/${COMMIT}/work")

function(run)
    execute_process(COMMAND ${ARGV} COMMAND_ERROR_IS_FATAL ANY)
endfunction()

function(build)
    file(REMOVE_RECURSE "${work}")
    run(git init --quiet "${work}/source")
    run(git -C "${work}/source" fetch --quiet --depth 1 "${REPOSITORY}" "${COMMIT}")
    run(git -C "${work}/source" -c advice.detachedHead=false checkout --quiet FETCH_HEAD)
    # Only what Metal needs. The compiler then has no other dependencies, and is
    # kept from downloading any.
    run("${CMAKE_COMMAND}" --log-level=WARNING -S "${work}/source" -B "${work}/build" -G Ninja
        "-DCMAKE_MAKE_PROGRAM=${NINJA}" "-DPython3_EXECUTABLE=${PYTHON}"
        -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_FULLY_DISCONNECTED=ON
        -DBUILD_TESTING=OFF -DIREE_BUILD_TESTS=OFF -DIREE_BUILD_BENCHMARKS=OFF
        -DIREE_ENABLE_LIBBACKTRACE=OFF -DIREE_HAL_DRIVER_DEFAULTS=OFF
        -DIREE_HAL_DRIVER_AMD=OFF -DIREE_HAL_DRIVER_AMD_GPU=OFF -DIREE_HAL_DRIVER_AMD_XDNA=OFF
        -DIREE_HAL_DRIVER_METAL=OFF -DIREE_HAL_DRIVER_TASK=ON -DIREE_ENABLE_VULKAN=OFF
        -DAMDF_BUILD=OFF -DLIBHRX_BUILD=OFF
        -DLOOM_TARGET_DEFAULT=OFF -DLOOM_TARGET_ALL_METAL=ON
        -DLOOM_SERVE_IMAGE_INPUT=OFF -DLOOM_SERVE_AUDIO_CODECS=)
    run("${CMAKE_COMMAND}" --build "${work}/build" --target loom-compile -- --quiet)
    file(RENAME "${work}/build/loom/src/loom/tools/loom-compile/loom-compile" "${kept}")
    file(REMOVE_RECURSE "${work}")
endfunction()

# Two build trees may want the compiler at the same time.
file(MAKE_DIRECTORY "${CACHE}/${COMMIT}")
file(LOCK "${CACHE}/${COMMIT}/lock")
if(NOT EXISTS "${kept}")
    build()
endif()
file(COPY_FILE "${kept}" "${OUTPUT}")
file(TOUCH "${OUTPUT}")
