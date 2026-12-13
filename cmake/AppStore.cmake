set(VW_APP_PICTURES "${CMAKE_CURRENT_LIST_DIR}/../projects/VWClient/resources/Assets.xcassets")

# What the App Store and the home screen ask of every app of this project.
function(vw_prepare_for_store target)
    # tools/icon/draw_icon.py draws the icon for all systems.
    target_sources(${target} PRIVATE "${VW_APP_PICTURES}")
    set_source_files_properties("${VW_APP_PICTURES}" TARGET_DIRECTORY ${target}
        PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(${target} PROPERTIES
        XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon)
endfunction()
