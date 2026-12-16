include(../VWScreen/ScreenApp.cmake)
include(LoomRenderBundle)

vw_add_screen_app(VisionWorldMac)
vw_bundle_loom_render_kernels(VisionWorldMac)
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
