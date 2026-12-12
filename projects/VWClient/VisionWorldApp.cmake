enable_language(Swift)

set(VW_BUNDLE_ID "com.visionworld.client" CACHE STRING "Bundle identifier of the app")
set(VW_APPLE_TEAM "" CACHE STRING "Apple developer team that signs the app")

file(GLOB app_sources CONFIGURE_DEPENDS src/*/*.swift)
file(GLOB app_shaders CONFIGURE_DEPENDS src/Map/*.metal src/Render/*.metal)
file(GLOB app_textures CONFIGURE_DEPENDS resources/textures/*.ktx)

add_executable(VisionWorld MACOSX_BUNDLE ${app_sources} ${app_shaders} ${app_textures}
    resources/Info.plist)
# Without this, CMake lists the shaders in the project but never compiles them.
set_source_files_properties(${app_shaders} PROPERTIES LANGUAGE METAL)
set_source_files_properties(${app_textures} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" FILES ${app_sources})
source_group("Shaders" FILES ${app_shaders})
source_group("Textures" FILES ${app_textures})
target_link_libraries(VisionWorld PRIVATE VWClient "-framework SwiftUI")

set_target_properties(VisionWorld PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist"
    XCODE_GENERATE_SCHEME ON
    XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic
    XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION 1
    # So that crash reports can name our lines.
    XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT dwarf-with-dsym
    XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${VW_APPLE_TEAM}"
    XCODE_ATTRIBUTE_GCC_GENERATE_DEBUGGING_SYMBOLS YES
    XCODE_ATTRIBUTE_INFOPLIST_FILE "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist"
    # CMake would name the headset's SDK here, which breaks simulator builds.
    XCODE_ATTRIBUTE_LIBRARY_SEARCH_PATHS "$(SDKROOT)/usr/lib/swift"
    XCODE_ATTRIBUTE_MARKETING_VERSION "${PROJECT_VERSION}"
    XCODE_ATTRIBUTE_MTL_HEADER_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/include"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${VW_BUNDLE_ID}"
    XCODE_ATTRIBUTE_SUPPORTED_PLATFORMS "xros xrsimulator"
    XCODE_ATTRIBUTE_SWIFT_OBJC_BRIDGING_HEADER
        "${CMAKE_CURRENT_SOURCE_DIR}/include/VWClient/App/SwiftBridge.h"
    XCODE_ATTRIBUTE_SWIFT_VERSION 5.0
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY 7
)
