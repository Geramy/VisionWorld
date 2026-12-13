find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_test(NAME Deploy.PrivateNamesStopAnApp
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/check_app_test.py")
