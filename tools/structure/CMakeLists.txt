find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_test(NAME Structure.Repository
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/structure_check.py" "${CMAKE_SOURCE_DIR}")
add_test(NAME Structure.CheckerSelfTest
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/structure_check_test.py")
add_test(NAME Structure.LostTestsSelfTest
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/lost_tests_test.py")
