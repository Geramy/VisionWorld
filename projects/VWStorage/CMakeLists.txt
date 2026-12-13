add_library(VWStorage
    src/Inventory/EntryRows.cpp
    src/Inventory/GiftRows.cpp
    src/Inventory/PostgresInventoryStore.cpp
    src/Land/LandFormat.cpp
    src/Land/LandLoader.cpp
    src/Land/LandWriter.cpp
    src/Land/PeopleLoader.cpp
    src/Land/PeopleWriter.cpp
    src/Land/PostgresLandStore.cpp
    src/Mail/PostgresMailStore.cpp
    src/Mail/OrderShelf.cpp
    src/Mail/ReportShelf.cpp
    src/Postgres/Connection.cpp
    src/Postgres/DatabaseAddress.cpp
    src/Postgres/DatabaseError.cpp
    src/Postgres/Parameters.cpp
    src/Postgres/Rows.cpp
    src/Schema/SchemaUpdate.cpp
    src/Schema/StoreLink.cpp
    src/Models/ModelRows.cpp
    src/Things/ThingLoader.cpp
    src/Things/ThingWriter.cpp
    src/Tool/ReportPrinter.cpp
    src/Tool/ModelTable.cpp
    src/Tool/ThingList.cpp
)
add_library(VW::Storage ALIAS VWStorage)
target_include_directories(VWStorage PUBLIC include)
target_link_libraries(VWStorage PUBLIC VW::Inventory VW::Land PostgreSQL::PostgreSQL PRIVATE VW::Files VW::CompilerOptions)

add_executable(vw_database src/Tool/DatabaseMain.cpp)
target_link_libraries(vw_database PRIVATE VW::Files VW::Storage VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWStorageTests
        tests/Inventory/LostInventoryAnswerTest.cpp
        tests/Inventory/PostgresInventoryStoreTest.cpp
        tests/Land/LandFormatTest.cpp
        tests/Land/LostAnswerTest.cpp
        tests/Land/PostgresLandStoreTest.cpp
        tests/Land/SharedDatabaseTest.cpp
        tests/Mail/PostgresMailStoreTest.cpp
        tests/Mail/OrderShelfTest.cpp
        tests/Mail/ReportShelfTest.cpp
        tests/Postgres/ConnectionTest.cpp
        tests/Postgres/DatabaseAddressTest.cpp
        tests/Removal/RemovedPersonTest.cpp
        tests/Schema/SchemaUpdateTest.cpp
        tests/Support/UnreliableLink.cpp
        tests/Models/StoredModelsTest.cpp
        tests/Things/StoredThingsTest.cpp
        tests/Tool/ReportPrinterTest.cpp
        tests/Tool/ThingListTest.cpp
    )
    target_compile_definitions(VWStorageTests PRIVATE
        VW_MIGRATIONS="${CMAKE_CURRENT_SOURCE_DIR}/migrations")
    target_link_libraries(VWStorageTests PRIVATE
        VW::Files VW::Storage VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWStorageTests)

    add_executable(vw_storage_trial src/Trial/Trial.cpp src/Trial/TrialMain.cpp)
    target_link_libraries(vw_storage_trial PRIVATE VW::Storage VW::CompilerOptions)
endif()

vw_show_folders()
