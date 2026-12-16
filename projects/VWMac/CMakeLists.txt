include(../VWScreen/ScreenApp.cmake)

vw_add_screen_app(VisionWorldMac)
foreach(_loom_k LoomWorldTrace LoomWorldTraceHilly LoomFindEdges LoomEdge2Prim LoomEdgeResolve LoomEdgeResolveQ LoomEdgeResolveRt LoomShadowDepth LoomShadowDepthRt LoomPreZ LoomPreZHilly LoomPreZRt LoomPreZHillyRt LoomBakeClouds)
    set(_loom_mac_lib "${CMAKE_SOURCE_DIR}/build/kernels/render/${_loom_k}.apple10.metallib")
    if(EXISTS "${_loom_mac_lib}")
        target_sources(VisionWorldMac PRIVATE "${_loom_mac_lib}")
        set_source_files_properties("${_loom_mac_lib}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    endif()
endforeach()
set_target_properties(VisionWorldMac PROPERTIES
    # The rest of the project is for the headset, unless a target says otherwise.
    XCODE_ATTRIBUTE_SDKROOT macosx
    XCODE_ATTRIBUTE_SUPPORTED_PLATFORMS macosx
    XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/VisionWorldMac.entitlements"
    XCODE_ATTRIBUTE_ENABLE_HARDENED_RUNTIME YES
    XCODE_ATTRIBUTE_SWIFT_OBJC_BRIDGING_HEADER
        "${CMAKE_CURRENT_SOURCE_DIR}/../VWScreen/include/VWScreen/App/ScreenBridge.h"
)

vw_show_folders()
