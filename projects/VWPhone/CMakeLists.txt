enable_language(OBJCXX)

add_library(VWPhone STATIC
    src/Mode/VWModeKeeper.mm
)
target_include_directories(VWPhone PUBLIC include)
target_compile_options(VWPhone PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
# The Xcode generator ignores options for one language.
set_target_properties(VWPhone PROPERTIES XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
target_link_libraries(VWPhone
    PUBLIC VWPairingApple "-framework Foundation" "-framework UIKit"
    PRIVATE VW::CompilerOptions)

include(../VWScreen/ScreenApp.cmake)
include(LoomRenderBundle)

# For the iPhone and the iPad.
vw_add_screen_app(VisionWorldPhone)
vw_bundle_loom_render_kernels(VisionWorldPhone)
target_sources(VisionWorldPhone PRIVATE ../VWPairing/src/Pages/PairedDeviceRow.swift)
target_link_libraries(VisionWorldPhone PRIVATE VWPhone)
set_target_properties(VisionWorldPhone PROPERTIES
    # The rest of the project is for the headset, unless a target says otherwise.
    XCODE_ATTRIBUTE_SDKROOT iphoneos
    XCODE_ATTRIBUTE_SUPPORTED_PLATFORMS "iphoneos iphonesimulator"
    XCODE_ATTRIBUTE_SWIFT_OBJC_BRIDGING_HEADER
        "${CMAKE_CURRENT_SOURCE_DIR}/include/VWPhone/App/PhoneBridge.h"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
)

vw_show_folders()
