add_library(VWLand
    src/Access/AccessList.cpp
    src/Access/AccessRules.cpp
    src/Access/Answer.cpp
    src/Access/PermissionResolver.cpp
    src/Areas/CityGround.cpp
    src/Areas/CityIndex.cpp
    src/Areas/LandMap.cpp
    src/Areas/LandRules.cpp
    src/Areas/LandWithoutOwner.cpp
    src/Areas/PublicAccess.cpp
    src/Core/Name.cpp
    src/Mail/MemoryMailStore.cpp
    src/Office/AreaCommands.cpp
    src/Office/LandLedger.cpp
    src/Office/ModelCommands.cpp
    src/Office/ModelUse.cpp
    src/Office/OperatorCommands.cpp
    src/Office/PeopleCommands.cpp
    src/Office/RegionCommands.cpp
    src/Office/ThingCommands.cpp
    src/People/AdmissionRules.cpp
    src/People/FriendRules.cpp
    src/People/GroupRules.cpp
    src/People/LookRules.cpp
    src/People/People.cpp
    src/People/PeopleRules.cpp
    src/Regions/RegionMap.cpp
    src/Regions/RegionRules.cpp
    src/Storage/MemoryLandStore.cpp
    src/Things/ThingBook.cpp
    src/Things/ThingRules.cpp
    src/Things/ThingsHome.cpp
)
add_library(VW::Land ALIAS VWLand)
target_include_directories(VWLand PUBLIC include)
find_package(Threads REQUIRED)
target_link_libraries(VWLand PUBLIC VW::Shared Threads::Threads PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWLandTests
        tests/Access/AccessListTest.cpp
        tests/Access/AccessRulesTest.cpp
        tests/Access/PermissionOrderTest.cpp
        tests/Access/PermissionResolverTest.cpp
        tests/Areas/CityIndexTest.cpp
        tests/Areas/LandMapTest.cpp
        tests/Areas/LandRulesTest.cpp
        tests/Areas/LandSplittingTest.cpp
        tests/Areas/LettingGoTest.cpp
        tests/Areas/PublicRoadTest.cpp
        tests/Core/ChangesTest.cpp
        tests/Core/NameTest.cpp
        tests/Mail/MemoryMailStoreTest.cpp
        tests/Models/ImportingTest.cpp
        tests/Models/PaintedSkinsTest.cpp
        tests/Office/LandOfficeTest.cpp
        tests/Office/VanishedOwnerTest.cpp
        tests/People/AdmissionRulesTest.cpp
        tests/People/FriendRulesTest.cpp
        tests/People/GroupRulesTest.cpp
        tests/People/LookRulesTest.cpp
        tests/People/PeopleRulesTest.cpp
        tests/Regions/RegionRulesTest.cpp
        tests/Storage/LandStorageTest.cpp
        tests/Storage/WaitingChangesTest.cpp
        tests/Things/PlacingThingsTest.cpp
        tests/Things/ThingBookTest.cpp
        tests/Things/ThingsHomeTest.cpp
    )
    target_link_libraries(VWLandTests PRIVATE VW::Land VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWLandTests)

    add_executable(vw_land_speed src/Speed/LandSpeedMain.cpp)
    target_link_libraries(vw_land_speed PRIVATE VW::Land VW::CompilerOptions)
endif()

vw_show_folders()
