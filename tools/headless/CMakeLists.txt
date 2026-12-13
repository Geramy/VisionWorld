add_test(NAME Headless.ServerAndBots
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/headless_check.py"
            "$<TARGET_FILE:vw_server>" "$<TARGET_FILE:vw_bot>")

# Skipped when the machine has no time left, as that says nothing about the server.
add_test(NAME Headless.ServerKeepsPace
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/pace_check.py"
            "$<TARGET_FILE:vw_server>" "$<TARGET_FILE:vw_bot>")
set_tests_properties(Headless.ServerKeepsPace PROPERTIES SKIP_RETURN_CODE 77)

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

# In real time, for some twenty seconds. To leave such tests out: ctest -LE long
add_test(NAME Headless.BadLinks
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/bad_link_check.py"
            "$<TARGET_FILE:vw_server>" "$<TARGET_FILE:vw_bad_link>" "$<TARGET_FILE:vw_bot>")
set_tests_properties(Headless.BadLinks PROPERTIES LABELS long TIMEOUT 300)

# These need the machine's time.
set_tests_properties(Headless.ServerAndBots Headless.ServerKeepsPace Headless.BadLinks
    PROPERTIES RUN_SERIAL TRUE)
