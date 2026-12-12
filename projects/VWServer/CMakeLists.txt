set(vw_nature_sources
    src/Nature/AreaLibrary.cpp
    src/Nature/Drainage.cpp
    src/Nature/FineGround.cpp
    src/Nature/Gullies.cpp
    src/Nature/Lakes.cpp
    src/Nature/LandArea.cpp
    src/Nature/LandAreas.cpp
    src/Nature/LandPlan.cpp
    src/Nature/LandSquare.cpp
    src/Nature/ReliefMaker.cpp
    src/Nature/RiverCourse.cpp
    src/Nature/Rivers.cpp
    src/Nature/SmoothGround.cpp
    src/Nature/StartHill.cpp
    src/Nature/WaterWear.cpp
)
# Nobody could wait for an area that debug code works out.
set_source_files_properties(${vw_nature_sources} src/Land/LandNoise.cpp PROPERTIES
    COMPILE_OPTIONS "$<$<CONFIG:Debug>:-O2>")

add_library(VWServer
    src/App/ServerOptions.cpp
    src/Chat/ChatLimit.cpp
    src/Chat/MailRules.cpp
    src/Chat/NearbyChat.cpp
    src/Chat/NewMessage.cpp
    src/Friends/FriendBook.cpp
    src/Friends/FriendsDesk.cpp
    src/Interest/AvatarSchedule.cpp
    src/Interest/AvatarUpdates.cpp
    src/Interest/InterestCell.cpp
    src/Interest/InterestGrid.cpp
    src/Land/ChangedLand.cpp
    src/Land/LandGenerator.cpp
    src/Land/LandNoise.cpp
    src/Land/LandOverviews.cpp
    src/Land/LandStore.cpp
    src/Land/LandStreamer.cpp
    src/Land/LandView.cpp
    ${vw_nature_sources}
    src/Ownership/AccessReader.cpp
    src/Ownership/BorderGuard.cpp
    src/Ownership/CityPlans.cpp
    src/Ownership/CityUseReader.cpp
    src/Ownership/LandNames.cpp
    src/Ownership/OwnLand.cpp
    src/Presence/ArrivalLimit.cpp
    src/Presence/Doorkeeper.cpp
    src/Presence/PresenceNews.cpp
    src/Presence/PresenceView.cpp
    src/Travel/OpenView.cpp
    src/Travel/StandingPlace.cpp
    src/Travel/TravelDesk.cpp
    src/Weather/WeatherStation.cpp
    src/World/CrowdMap.cpp
    src/World/HeightRules.cpp
    src/World/MoveValidator.cpp
    src/World/PlayerSession.cpp
    src/World/SessionTable.cpp
)
add_library(VW::Server ALIAS VWServer)
target_include_directories(VWServer PUBLIC include)
target_link_libraries(VWServer PUBLIC VW::Shared VW::Land PRIVATE VW::CompilerOptions)
# Joining a multiplication and an addition rounds differently, and only some processors can.
target_compile_options(VWServer PUBLIC -ffp-contract=off)

if(PostgreSQL_FOUND)
    target_link_libraries(VWServer PUBLIC VW::Storage)
    target_compile_definitions(VWServer PUBLIC VW_HAS_DATABASE)
endif()

add_executable(vw_server src/main.cpp)
target_link_libraries(vw_server PRIVATE VW::Server VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWServerTests
        tests/App/ServerOptionsTest.cpp
        tests/Chat/ChatDeskTest.cpp
        tests/Chat/MailDeskTest.cpp
        tests/Friends/FriendsDeskTest.cpp
        tests/Interest/AvatarUpdatesTest.cpp
        tests/Interest/InterestGridTest.cpp
        tests/Land/ChangedLandTest.cpp
        tests/Land/LandGeneratorTest.cpp
        tests/Land/LandOverviewsTest.cpp
        tests/Land/LandStoreTest.cpp
        tests/Land/LandStreamerTest.cpp
        tests/Nature/AreaLibraryTest.cpp
        tests/Nature/DrainageTest.cpp
        tests/Nature/LandAreaTest.cpp
        tests/Nature/LandPlanTest.cpp
        tests/Ownership/BordersTest.cpp
        tests/Ownership/CityUsesTest.cpp
        tests/Ownership/LandInspectorTest.cpp
        tests/Ownership/LandNewsTest.cpp
        tests/Ownership/OwnersRowsTest.cpp
        tests/Ownership/OwnershipDeskTest.cpp
        tests/Presence/ArrivalLimitTest.cpp
        tests/Presence/ChurnTest.cpp
        tests/Presence/DoorkeeperTest.cpp
        tests/Presence/HostileCrowdTest.cpp
        tests/Presence/PresenceViewTest.cpp
        tests/Travel/ArrivalTest.cpp
        tests/Travel/OpenViewTest.cpp
        tests/Travel/TravelDeskTest.cpp
        tests/Weather/WeatherStationTest.cpp
        tests/World/CrowdMapTest.cpp
        tests/World/HeightRulesTest.cpp
        tests/World/MoveValidatorTest.cpp
        tests/World/PersonProofTest.cpp
        tests/World/WorldServerTest.cpp
    )
    target_link_libraries(VWServerTests PRIVATE VW::Server VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWServerTests)
endif()

vw_show_folders()
