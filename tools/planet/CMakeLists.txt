# Makes assets-built/planet/planet.plan, see docs/Planet.md. Not part of `all`.
find_package(Threads REQUIRED)
add_executable(vw_make_planet EXCLUDE_FROM_ALL
    Climate.cpp
    Heights.cpp
    Mouths.cpp
    Plates.cpp
    RingNet.cpp
    Water.cpp
    make_planet.cpp)
target_link_libraries(vw_make_planet PRIVATE VW::Nature Threads::Threads VW::CompilerOptions)
# Every machine rounds alike, or each would make another planet.
target_compile_options(vw_make_planet PRIVATE -ffp-contract=off)
