add_library(VWInventory
    src/Office/InventoryLedger.cpp
    src/Rules/ContentCheck.cpp
    src/Rules/CopyRules.cpp
    src/Rules/FreeNames.cpp
    src/Rules/GiftRules.cpp
    src/Rules/InventoryRules.cpp
    src/Rules/TrashRules.cpp
    src/Storage/MemoryInventoryStore.cpp
    src/Tree/EntryTree.cpp
    src/Tree/NameSearch.cpp
)
add_library(VW::Inventory ALIAS VWInventory)
target_include_directories(VWInventory PUBLIC include)
target_link_libraries(VWInventory PUBLIC VW::Land VW::Shared PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWInventoryTests
        tests/Gifts/GiftTest.cpp
        tests/Office/InventoryOfficeTest.cpp
        tests/Rules/CopyRulesTest.cpp
        tests/Rules/InventoryRulesTest.cpp
        tests/Rules/RightsTest.cpp
        tests/Rules/TrashRulesTest.cpp
        tests/Storage/MemoryInventoryStoreTest.cpp
        tests/Tree/EntryTreeTest.cpp
        tests/Tree/NameSearchTest.cpp
    )
    target_link_libraries(VWInventoryTests
        PRIVATE VW::Inventory VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWInventoryTests)
endif()
