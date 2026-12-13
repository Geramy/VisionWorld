# vw_add_notices(<app>): puts the licences of what others wrote into the app, for its page
# Acknowledgements. They come from third_party/notices.
function(vw_add_notices target)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(script "${PROJECT_SOURCE_DIR}/tools/notices/notices.py")
    set(notices "${CMAKE_CURRENT_BINARY_DIR}/Notices.json")
    file(GLOB_RECURSE texts CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/third_party/notices/*")
    if(VW_WORLD_DOOR STREQUAL "nexus")
        set(parts nexus)
    endif()
    add_custom_command(
        OUTPUT "${notices}"
        COMMAND Python3::Interpreter "${script}" app "${notices}" ${parts}
        DEPENDS "${script}" ${texts}
        VERBATIM)
    target_sources(${target} PRIVATE "${notices}")
    set_source_files_properties("${notices}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    source_group("Resources" FILES "${notices}")
endfunction()
