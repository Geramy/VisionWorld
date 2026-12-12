include(FetchContent)

set(VW_FLATBUFFERS_VERSION 25.12.19)

# A cross build cannot run the compiler it builds, so it uses one from the host.
set(FLATBUFFERS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FLATBUFFERS_INSTALL OFF CACHE BOOL "" FORCE)
set(FLATBUFFERS_BUILD_FLATHASH OFF CACHE BOOL "" FORCE)
if(CMAKE_CROSSCOMPILING)
    set(FLATBUFFERS_BUILD_FLATC OFF CACHE BOOL "" FORCE)
else()
    set(FLATBUFFERS_BUILD_FLATC ON CACHE BOOL "" FORCE)
endif()

FetchContent_Declare(
    flatbuffers
    GIT_REPOSITORY https://github.com/google/flatbuffers.git
    GIT_TAG        7e163021e59cca4f8e1e35a7c828b5c6b7915953  # v25.12.19
    EXCLUDE_FROM_ALL
    SYSTEM
)
FetchContent_MakeAvailable(flatbuffers)

if(CMAKE_CROSSCOMPILING)
    find_program(VW_FLATC flatc REQUIRED NO_CMAKE_FIND_ROOT_PATH)
    execute_process(COMMAND "${VW_FLATC}" --version
                    OUTPUT_VARIABLE vw_flatc_version OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT vw_flatc_version STREQUAL "flatc version ${VW_FLATBUFFERS_VERSION}")
        message(FATAL_ERROR "Need flatc ${VW_FLATBUFFERS_VERSION}, found '${vw_flatc_version}' "
                            "at ${VW_FLATC}. Set VW_FLATC to a matching compiler.")
    endif()
    set(VW_FLATC_DEPENDS)
else()
    set(VW_FLATC "$<TARGET_FILE:flatc>")
    set(VW_FLATC_DEPENDS flatc)
endif()
