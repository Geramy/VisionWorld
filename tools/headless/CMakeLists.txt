add_test(NAME Headless.ServerAndBots
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/headless_check.py"
            "$<TARGET_FILE:vw_server>" "$<TARGET_FILE:vw_bot>")

add_test(NAME Headless.LandInMemory
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/land_check.py"
            "$<TARGET_FILE:vw_trusting_server>" "$<TARGET_FILE:vw_land_story>")
set_tests_properties(Headless.LandInMemory PROPERTIES TIMEOUT 300)
if(PostgreSQL_FOUND)
    add_test(NAME Headless.LandInDatabase
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/land_check.py"
                "$<TARGET_FILE:vw_trusting_server>" "$<TARGET_FILE:vw_land_story>"
                "$<TARGET_FILE_DIR:vw_database>")
    set_tests_properties(Headless.LandInDatabase PROPERTIES TIMEOUT 600 SKIP_RETURN_CODE 77)
endif()
