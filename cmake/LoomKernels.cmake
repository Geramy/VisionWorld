# vw_add_loom_kernels(<target> <kernel.loom>...)
#
# Compiles compute kernels for the M5 and puts them into the app's resources. For
# src/Work/Move.loom these are Move.visionos.metallib and Move.visionos-simulator.metallib,
# because the system runs a library only where it was made for and one Xcode project
# builds for both. Without VW_LOOM this does nothing.
function(vw_add_loom_kernels target)
    if(NOT VW_LOOM)
        return()
    endif()
    set(output_dir "${CMAKE_CURRENT_BINARY_DIR}/loom")
    file(MAKE_DIRECTORY "${output_dir}")
    set(libraries)

    foreach(kernel IN LISTS ARGN)
        cmake_path(GET kernel STEM name)
        cmake_path(ABSOLUTE_PATH kernel)
        foreach(platform visionos visionos-simulator)
            set(library "${output_dir}/${name}.${platform}.metallib")
            add_custom_command(
                OUTPUT "${library}"
                COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/cmake/loom/compile_kernel.py"
                        "${VW_LOOM_COMPILE}" "metallib-${platform}" "${kernel}" "${library}"
                DEPENDS "${kernel}" "${VW_LOOM_COMPILE}"
                        "${PROJECT_SOURCE_DIR}/cmake/loom/compile_kernel.py"
                COMMENT "Compiling ${name}.loom for ${platform}"
                VERBATIM)
            list(APPEND libraries "${library}")
        endforeach()
    endforeach()

    target_sources(${target} PRIVATE ${libraries})
    add_dependencies(${target} loom_compile)
    set_source_files_properties(${libraries} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    source_group("Loom" FILES ${libraries})
endfunction()
