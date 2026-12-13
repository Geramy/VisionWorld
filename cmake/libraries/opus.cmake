include(FetchContent)

# The sound of voices. Licence: BSD with three clauses, and free patent licences; see COPYING there.
set(OPUS_INSTALL_PKG_CONFIG_MODULE OFF CACHE BOOL "" FORCE)
set(OPUS_INSTALL_CMAKE_CONFIG_MODULE OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    opus
    GIT_REPOSITORY https://github.com/xiph/opus.git
    GIT_TAG        22244de5a79bd1d6d623c32e72bf1954b56235be  # v1.6.1
    EXCLUDE_FROM_ALL
    SYSTEM
)
FetchContent_MakeAvailable(opus)
