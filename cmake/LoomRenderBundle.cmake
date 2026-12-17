# Bundles Loom render kernels (`*.apple10.metallib`) into Apple app Resources
# (prefers `build/kernels/render/`, falls back to `projects/VWLoomRender/kernels/prebuilt/`).
function(vw_bundle_loom_render_kernels target)
    foreach(_loom_k
        LoomWorldTrace LoomWorldTraceHilly LoomFindEdges LoomEdge2Prim
        LoomEdgeResolve LoomEdgeResolveQ LoomEdgeResolveRt
        LoomShadowDepth LoomShadowDepthRt
        LoomPreZ LoomPreZHilly LoomPreZRt LoomPreZHillyRt
        LoomBakeClouds)
        set(_loom_lib "${CMAKE_SOURCE_DIR}/build/kernels/render/${_loom_k}.apple10.metallib")
        if(NOT EXISTS "${_loom_lib}")
            set(_loom_lib "${CMAKE_SOURCE_DIR}/projects/VWLoomRender/kernels/prebuilt/${_loom_k}.apple10.metallib")
        endif()
        if(EXISTS "${_loom_lib}")
            target_sources(${target} PRIVATE "${_loom_lib}")
            set_source_files_properties("${_loom_lib}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
        endif()
    endforeach()
endfunction()
