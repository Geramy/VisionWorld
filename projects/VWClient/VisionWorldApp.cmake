enable_language(Swift)
include(AppStore)
include(Notices)

set(VW_BUNDLE_ID "com.visionworld.client" CACHE STRING "Bundle identifier of the app")
set(VW_APPLE_TEAM "" CACHE STRING "Apple developer team that signs the app")

file(GLOB app_sources CONFIGURE_DEPENDS src/*/*.swift)
file(GLOB app_shaders CONFIGURE_DEPENDS src/*/*.metal)
file(GLOB app_textures CONFIGURE_DEPENDS resources/textures/*.ktx)
file(GLOB app_portraits CONFIGURE_DEPENDS resources/portraits/*.jpg)

set(VW_PEOPLE_DIR "" CACHE PATH
    "What tools/avatar/pack_people.py wrote. Without it the others are simple figures")
if(VW_PEOPLE_DIR)
    file(GLOB app_people CONFIGURE_DEPENDS ${VW_PEOPLE_DIR}/*.vwperson
        ${VW_PEOPLE_DIR}/*.vwform ${VW_PEOPLE_DIR}/*.ktx)
endif()
if(NOT app_people MATCHES "\\.vwperson")
    message(WARNING "No people in this app: VW_PEOPLE_DIR is \"${VW_PEOPLE_DIR}\" and has no "
        ".vwperson files. The others will be simple figures.")
endif()

add_executable(VisionWorld MACOSX_BUNDLE ${app_sources} ${app_shaders} ${app_textures} ${app_portraits}
    ${app_people} resources/Info.plist)
# Without this, CMake lists the shaders in the project but never compiles them.
set_source_files_properties(${app_shaders} PROPERTIES LANGUAGE METAL)
set_source_files_properties(${app_textures} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
set_source_files_properties(${app_portraits} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/portraits)
set_source_files_properties(${app_people} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/people)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" FILES ${app_sources})
source_group("Shaders" FILES ${app_shaders})
source_group("Textures" FILES ${app_textures})
source_group("Portraits" FILES ${app_portraits})
source_group("People" FILES ${app_people})
target_link_libraries(VisionWorld PRIVATE VWClient "-framework SwiftUI")

target_sources(VisionWorld PRIVATE ../VWPairing/src/Pages/PairedDeviceRow.swift)
set_target_properties(VisionWorld PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist"
    XCODE_GENERATE_SCHEME ON
    XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic
    # So that crash reports can name our lines.
    XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT dwarf-with-dsym
    XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${VW_APPLE_TEAM}"
    XCODE_ATTRIBUTE_GCC_GENERATE_DEBUGGING_SYMBOLS YES
    XCODE_ATTRIBUTE_INFOPLIST_FILE "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist"
    # CMake would name the headset's SDK here, which breaks simulator builds.
    XCODE_ATTRIBUTE_LIBRARY_SEARCH_PATHS "$(SDKROOT)/usr/lib/swift"
    XCODE_ATTRIBUTE_MTL_HEADER_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/include"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${VW_BUNDLE_ID}"
    XCODE_ATTRIBUTE_SUPPORTED_PLATFORMS "xros xrsimulator"
    XCODE_ATTRIBUTE_SWIFT_OBJC_BRIDGING_HEADER
        "${CMAKE_CURRENT_SOURCE_DIR}/include/VWClient/App/SwiftBridge.h"
    XCODE_ATTRIBUTE_SWIFT_VERSION 5.0
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY 7
)
if(VW_PERSONA_TEST)
    set_target_properties(VisionWorld PROPERTIES
        XCODE_ATTRIBUTE_INFOPLIST_KEY_NSCameraUsageDescription "This test looks at the video of your Persona and writes down numbers, such as how many pictures come. The pictures stay on this headset and are not kept."
        XCODE_ATTRIBUTE_SWIFT_ACTIVE_COMPILATION_CONDITIONS VW_PERSONA_TEST)
endif()
vw_prepare_for_store(VisionWorld)
vw_add_notices(VisionWorld)
