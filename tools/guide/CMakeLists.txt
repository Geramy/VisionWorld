find_package(Python3 REQUIRED COMPONENTS Interpreter)

# The pages in docs/create agree with the code, and no link in them leads nowhere.
add_test(NAME Guide.TablesAreUpToDate
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/maker_tables.py" --check)
