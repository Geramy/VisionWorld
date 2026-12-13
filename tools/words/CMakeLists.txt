# The table of rude words, as <VWWords/RudeWordTable_generated.hpp>. The list is fetched, so
# that none of it stands in the repository.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
include("${PROJECT_SOURCE_DIR}/cmake/libraries/profanity_list.cmake")

set(vw_words_root "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(vw_words_header "${vw_words_root}/VWWords/RudeWordTable_generated.hpp")
add_custom_command(
    OUTPUT "${vw_words_header}"
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/generate_cpp.py"
            "${VW_RUDE_WORDS}" "${vw_words_header}"
    DEPENDS generate_cpp.py "${VW_RUDE_WORDS}"
    COMMENT "Generating the table of rude words"
    VERBATIM)

add_custom_target(vw_words_generate DEPENDS "${vw_words_header}")
add_library(vw_words INTERFACE)
add_library(VW::Words ALIAS vw_words)
add_dependencies(vw_words vw_words_generate)
target_include_directories(vw_words INTERFACE "${vw_words_root}")
