find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_test(NAME Performance.CounterSelfTest
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/counts_test.py")
add_test(NAME Performance.ShaderTableSelfTest
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/shader_table_test.py")
add_test(NAME Performance.RaceSelfTest
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/race_test.py")
add_test(NAME Performance.HeavyLoadsSelfTest
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/heavy_loads_test.py")
