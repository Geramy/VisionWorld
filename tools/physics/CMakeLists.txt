if(APPLE AND NOT CMAKE_CROSSCOMPILING)
    # A window to throw and stack things in, without a server. Not part of `all`.
    add_executable(vw_physics_playground EXCLUDE_FROM_ALL
        playground/Playground.cpp
        playground/PlaygroundFilm.mm
        playground/PlaygroundScene.mm
        playground/PlaygroundView.mm
        playground/main.mm
    )
    set_source_files_properties(playground/PlaygroundFilm.mm playground/PlaygroundScene.mm
        playground/PlaygroundView.mm playground/main.mm PROPERTIES
        LANGUAGE CXX COMPILE_OPTIONS "-xobjective-c++;-fobjc-arc")
    target_link_libraries(vw_physics_playground PRIVATE VW::Physics VW::CompilerOptions
        "-framework AppKit" "-framework Metal" "-framework SceneKit")
endif()

# One line of numbers for each scene. physics_bench.py runs it and keeps the numbers.
add_executable(vw_physics_bench EXCLUDE_FROM_ALL bench/Scene.cpp bench/own.cpp)
target_link_libraries(vw_physics_bench PRIVATE VW::Physics VW::CompilerOptions)

# What the physics costs near one player, as the app measures it too.
add_executable(vw_physics_near EXCLUDE_FROM_ALL near/main.cpp)
target_link_libraries(vw_physics_near PRIVATE VW::ClientCore VW::CompilerOptions)

option(VW_PHYSICS_YARDSTICKS "Build Jolt and Box3D to compare our physics with" OFF)
if(VW_PHYSICS_YARDSTICKS)
    enable_language(C)
    include(libraries/physics_yardsticks)
    foreach(engine jolt box3d)
        add_executable(vw_physics_bench_${engine} EXCLUDE_FROM_ALL
            bench/Scene.cpp bench/Ground.cpp bench/${engine}.cpp)
        target_compile_options(vw_physics_bench_${engine} PRIVATE -ffp-contract=off)
    endforeach()
    target_link_libraries(vw_physics_bench_jolt PRIVATE VW::Shared Jolt)
    target_link_libraries(vw_physics_bench_box3d PRIVATE VW::Shared box3d)
endif()
