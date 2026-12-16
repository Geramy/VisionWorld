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

# Benchmarks BVH triangle-mesh contacts and raycasts on CPU and GPU (Metal / AMD gfx1151 / gfx1201).
add_executable(vw_mesh_bench EXCLUDE_FROM_ALL vw_mesh_bench.cpp)
target_link_libraries(vw_mesh_bench PRIVATE VW::Physics VW::CompilerOptions)

# Pure Loom 3D world ray-tracing benchmark across Apple M5, AMD Strix Halo (gfx1151), and RDNA 4 (gfx1201).
if(APPLE AND NOT CMAKE_CROSSCOMPILING)
    add_executable(vw_loom_world_bench EXCLUDE_FROM_ALL
        loom_world_bench/main.cpp
        loom_world_bench/MetalNativeRtBench.mm)
    set_source_files_properties(loom_world_bench/MetalNativeRtBench.mm PROPERTIES
        LANGUAGE CXX COMPILE_OPTIONS "-xobjective-c++;-fobjc-arc")
    target_link_libraries(vw_loom_world_bench PRIVATE VW::LoomRender VW::CompilerOptions
        "-framework Foundation" "-framework Metal")
else()
    add_executable(vw_loom_world_bench EXCLUDE_FROM_ALL loom_world_bench/main.cpp)
    target_link_libraries(vw_loom_world_bench PRIVATE VW::LoomRender VW::CompilerOptions)
endif()

if(APPLE AND NOT CMAKE_CROSSCOMPILING)
    add_executable(vw_rt_ai_bench EXCLUDE_FROM_ALL vw_rt_ai_bench.mm)
    set_source_files_properties(vw_rt_ai_bench.mm PROPERTIES
        LANGUAGE CXX COMPILE_OPTIONS "-xobjective-c++;-fobjc-arc")
    target_link_libraries(vw_rt_ai_bench PRIVATE VW::Physics VW::CompilerOptions
        "-framework Foundation" "-framework Metal")
endif()

# What the physics costs near one player, as the app measures it too.
add_executable(vw_physics_near EXCLUDE_FROM_ALL near/main.cpp)
target_link_libraries(vw_physics_near PRIVATE VW::ClientCore VW::CompilerOptions)

# What loose things cost a server, with everybody's news.
add_executable(vw_loose_cost EXCLUDE_FROM_ALL loose/main.cpp)
target_link_libraries(vw_loose_cost PRIVATE VW::Loose VW::CompilerOptions)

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
