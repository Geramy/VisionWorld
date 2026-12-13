add_test(NAME Database.RealPostgres
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/database_check.py"
            "$<TARGET_FILE_DIR:VWStorageTests>")
set_tests_properties(Database.RealPostgres PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200)
