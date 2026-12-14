enable_language(Swift)
include(AppStore)
include(Notices)
include(PeopleFolder)

set(VW_BUNDLE_ID "com.visionworld.client" CACHE STRING "Bundle identifier of the app")
set(VW_APPLE_TEAM "" CACHE STRING "Apple developer team that signs the app")

set(VW_SCREEN_DIR "${CMAKE_CURRENT_LIST_DIR}")
get_filename_component(VW_CLIENT_DIR "${VW_SCREEN_DIR}/../VWClient" ABSOLUTE)

# Makes an app of what all screens share and the Swift files in the caller's src. The caller
# names the platform and the bridge to Objective-C, and ends with vw_show_folders().
function(vw_add_screen_app target)
    file(GLOB own_sources CONFIGURE_DEPENDS src/*/*.swift)
    file(GLOB shared_sources CONFIGURE_DEPENDS "${VW_SCREEN_DIR}/src/*/*.swift")
    file(GLOB client_sources CONFIGURE_DEPENDS "${VW_CLIENT_DIR}/src/*/*.swift")
    # Much in these two is for the headset only, so they name what all devices share.
    list(FILTER client_sources EXCLUDE REGEX "/src/(App|Menu)/")
    list(APPEND client_sources "${VW_CLIENT_DIR}/src/App/PlayerCare.swift"
        "${VW_CLIENT_DIR}/src/App/ServerChoice.swift")
    foreach(file ControllerMenuButton ControllerMenuNavigation MenuHome MenuPage MenuPages MenuRow WorldMenu)
        list(APPEND client_sources "${VW_CLIENT_DIR}/src/Menu/${file}.swift")
    endforeach()
    file(GLOB shaders CONFIGURE_DEPENDS "${VW_CLIENT_DIR}/src/*/*.metal")
    file(GLOB textures CONFIGURE_DEPENDS "${VW_CLIENT_DIR}/resources/textures/*.ktx")
    vw_find_people(people)
    file(GLOB portraits CONFIGURE_DEPENDS "${VW_CLIENT_DIR}/resources/portraits/*.jpg")
    file(GLOB skins CONFIGURE_DEPENDS "${VW_CLIENT_DIR}/resources/skins/*.png")
    # Only for the headset. Each app of a screen has its own page on how to move.
    list(FILTER shaders EXCLUDE REGEX "GazeArea")
    list(FILTER client_sources EXCLUDE REGEX "MovingPage|PhonePage")

    add_executable(${target} MACOSX_BUNDLE ${own_sources} ${shared_sources} ${client_sources}
        ${shaders} ${textures} ${portraits} ${skins} ${people} resources/Info.plist)
    # Without this, CMake lists the shaders in the project but never compiles them.
    set_source_files_properties(${shaders} PROPERTIES LANGUAGE METAL)
    set_source_files_properties(${textures} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_source_files_properties(${portraits} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/portraits)
    set_source_files_properties(${skins} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/skins)
    set_source_files_properties(${people} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/people)
    source_group(TREE "${VW_SCREEN_DIR}/src" PREFIX "All screens" FILES ${shared_sources})
    source_group(TREE "${VW_CLIENT_DIR}/src" PREFIX "All devices" FILES ${client_sources} ${shaders})
    source_group("Textures" FILES ${textures})
    source_group("Portraits" FILES ${portraits})
    source_group("Skins" FILES ${skins})
    source_group("People" FILES ${people})
    target_link_libraries(${target} PRIVATE VWScreen "-framework SwiftUI")

    set_target_properties(${target} PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist"
        XCODE_GENERATE_SCHEME ON
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic
        XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT dwarf-with-dsym
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${VW_APPLE_TEAM}"
        XCODE_ATTRIBUTE_GCC_GENERATE_DEBUGGING_SYMBOLS YES
        XCODE_ATTRIBUTE_INFOPLIST_FILE "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist"
        # CMake would name the headset's SDK here.
        XCODE_ATTRIBUTE_LIBRARY_SEARCH_PATHS "$(SDKROOT)/usr/lib/swift"
        XCODE_ATTRIBUTE_MTL_HEADER_SEARCH_PATHS "${VW_CLIENT_DIR}/include"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${VW_BUNDLE_ID}"
        XCODE_ATTRIBUTE_SWIFT_ACTIVE_COMPILATION_CONDITIONS "$<$<NOT:$<CONFIG:Release>>:VW_DEVELOPMENT>"
        XCODE_ATTRIBUTE_SWIFT_VERSION 5.0
    )
    vw_prepare_for_store(${target})
    vw_add_notices(${target})
endfunction()
