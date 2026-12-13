# The C++ names and tables of the skeleton, as <VWSkeleton/Skeleton..._generated.hpp>.
# Generated headers are never committed.
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(vw_skeleton_root "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(vw_skeleton_headers
    "${vw_skeleton_root}/VWSkeleton/SkeletonIds_generated.hpp"
    "${vw_skeleton_root}/VWSkeleton/SkeletonTables_generated.hpp"
    "${vw_skeleton_root}/VWSkeleton/SkinTemplate_generated.hpp")
add_custom_command(
    OUTPUT ${vw_skeleton_headers}
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/generate_cpp.py"
            "${vw_skeleton_root}/VWSkeleton"
    DEPENDS generate_cpp.py definition.py skeleton.json skin_template.py skin_template.json
    COMMENT "Generating the tables of the skeleton"
    VERBATIM)

add_custom_target(vw_skeleton_generate DEPENDS ${vw_skeleton_headers})
add_library(vw_skeleton INTERFACE)
add_library(VW::Skeleton ALIAS vw_skeleton)
add_dependencies(vw_skeleton vw_skeleton_generate)
target_include_directories(vw_skeleton INTERFACE "${vw_skeleton_root}")

add_test(NAME Avatar.TemplateFits
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/check_avatar.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/template/template.glb")
add_test(NAME Avatar.CheckerSelfTest
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/check_avatar_test.py")
add_test(NAME Avatar.PatternsOnSkirts
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/flared_test.py")
set_tests_properties(Avatar.PatternsOnSkirts PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME Avatar.MarksOnSkin
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/skin_marks_test.py")
set_tests_properties(Avatar.MarksOnSkin PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME Avatar.FineSkin
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/fine_skin_test.py")
set_tests_properties(Avatar.FineSkin PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME Avatar.TemplateForSkins
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/skin_template_test.py")
set_tests_properties(Avatar.TemplateForSkins PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME Avatar.ToneAndHairs
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/skin_tone_test.py")
set_tests_properties(Avatar.ToneAndHairs PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME Avatar.Tailor
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tailor_test.py")
set_tests_properties(Avatar.Tailor PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME Avatar.GuidesAreUpToDate
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/guide_tables.py" --check)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "visionOS")
    add_executable(vw_write_steps EXCLUDE_FROM_ALL write_steps.cpp)
    target_include_directories(vw_write_steps PRIVATE "${PROJECT_SOURCE_DIR}/projects/VWClientCore/tests/Body")
    target_link_libraries(vw_write_steps PRIVATE VW::ClientCore)
endif()
