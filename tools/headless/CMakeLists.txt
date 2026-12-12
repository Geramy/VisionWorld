add_test(NAME Headless.ServerAndBots
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/headless_check.py"
            "$<TARGET_FILE:vw_server>" "$<TARGET_FILE:vw_bot>")

add_test(NAME Headless.StoriesInMemory
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/story_check.py"
            "$<TARGET_FILE:vw_trusting_server>" "$<TARGET_FILE:vw_story>")
set_tests_properties(Headless.StoriesInMemory PROPERTIES TIMEOUT 300)
if(PostgreSQL_FOUND)
    add_test(NAME Headless.StoriesInDatabase
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/story_check.py"
                "$<TARGET_FILE:vw_trusting_server>" "$<TARGET_FILE:vw_story>"
                "$<TARGET_FILE_DIR:vw_database>")
    set_tests_properties(Headless.StoriesInDatabase PROPERTIES TIMEOUT 600 SKIP_RETURN_CODE 77)
endif()
