# The examples of docs/create/Scripts.md, where Luau's own programs are there to check them.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(VW_LUAU_ANALYZE luau-analyze)
find_program(VW_LUAU luau)

if(VW_LUAU_ANALYZE)
    file(GLOB examples "${CMAKE_CURRENT_SOURCE_DIR}/../../docs/create/scripts/*.luau")
    list(FILTER examples EXCLUDE REGEX "definition")
    add_test(NAME Scripts.ExamplesHaveRightTypes
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/check_types.py" "${VW_LUAU_ANALYZE}" ${examples})
endif()
if(VW_LUAU)
    add_test(NAME Scripts.ExamplesDoWhatTheySay
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/replay_scripts.py" "${VW_LUAU}")
endif()
