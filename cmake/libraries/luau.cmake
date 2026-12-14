include(FetchContent)

# Server-side Luau scripting engine (MIT). See third_party/notices/luau.txt.
set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_WEB OFF CACHE BOOL "" FORCE)
set(LUAU_EXTERN_C OFF CACHE BOOL "" FORCE)
set(LUAU_WERROR OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    luau
    GIT_REPOSITORY https://github.com/luau-lang/luau.git
    GIT_TAG        d87dca357ec377579c12e68651356f7d08fbedfb  # 0.750
    EXCLUDE_FROM_ALL
    SYSTEM
)
FetchContent_MakeAvailable(luau)
