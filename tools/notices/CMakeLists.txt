find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_test(NAME Notices.NothingIsMissing
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/notices.py" check)
