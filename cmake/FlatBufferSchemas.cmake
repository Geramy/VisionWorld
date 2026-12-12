# vw_add_schemas(<target> <schema>...)
#
# Generates one C++ header per schema into the build tree and exposes them as
# an interface library. A schema at schemas/movement/Move.fbs is included as
# <VWSchemas/movement/Move_generated.h>. Generated headers are never committed.
function(vw_add_schemas target)
    set(include_root "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set(headers)

    foreach(schema IN LISTS ARGN)
        cmake_path(GET schema PARENT_PATH subject)
        cmake_path(GET schema STEM name)
        set(output_dir "${include_root}/VWSchemas/${subject}")
        set(header "${output_dir}/${name}_generated.h")

        add_custom_command(
            OUTPUT "${header}"
            COMMAND "${VW_FLATC}" --cpp --cpp-std c++17 --scoped-enums --warnings-as-errors
                    --keep-prefix --include-prefix VWSchemas
                    -I "${CMAKE_CURRENT_SOURCE_DIR}"
                    -o "${output_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/${schema}"
            DEPENDS ${ARGN} ${VW_FLATC_DEPENDS}
            COMMENT "Generating ${subject}/${name}_generated.h"
            VERBATIM)
        list(APPEND headers "${header}")
    endforeach()

    add_custom_target(${target}_generate DEPENDS ${headers})
    add_library(${target} INTERFACE)
    add_dependencies(${target} ${target}_generate)
    target_include_directories(${target} SYSTEM INTERFACE "${include_root}")
    target_link_libraries(${target} INTERFACE flatbuffers)
endfunction()
