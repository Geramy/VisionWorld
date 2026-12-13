find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_test(NAME Performance.CounterSelfTest
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/counts_test.py")
