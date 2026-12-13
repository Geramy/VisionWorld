# Shows a project in Xcode with the folders it has on disk, headers included.
# Call it at the end of a project's CMakeLists.txt: groups count only for the targets added there.
function(vw_show_folders)
    if(NOT CMAKE_GENERATOR STREQUAL "Xcode")
        return()
    endif()

    get_filename_component(project "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
    vw_show_headers(${project} "include/${project}" src)
    vw_show_headers(${project}Tests tests)

    vw_show_tree("include/${project}" "Headers")
    vw_show_tree(src "Sources")
    vw_show_tree(tests "Tests")
    vw_show_tree(resources "Resources")
endfunction()

# Targets name only what is compiled. Xcode shows a header only if its target names it too.
function(vw_show_headers target)
    if(TARGET ${target})
        list(TRANSFORM ARGN REPLACE "(.+)" "${CMAKE_CURRENT_SOURCE_DIR}/\\1/*.hpp"
             OUTPUT_VARIABLE patterns)
        file(GLOB_RECURSE headers CONFIGURE_DEPENDS ${patterns})
        target_sources(${target} PRIVATE ${headers})
    endif()
endfunction()

function(vw_show_tree folder group)
    set(folder "${CMAKE_CURRENT_SOURCE_DIR}/${folder}")
    file(GLOB_RECURSE files CONFIGURE_DEPENDS "${folder}/*")
    if(files)
        source_group(TREE "${folder}" PREFIX "${group}" FILES ${files})
    endif()
endfunction()
