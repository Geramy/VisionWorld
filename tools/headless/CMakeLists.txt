add_test(NAME Headless.ServerAndBots
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/headless_check.py"
            "$<TARGET_FILE:vw_server>" "$<TARGET_FILE:vw_bot>")
