add_library(VWServer
    src/App/PlanetOptions.cpp
    src/App/ServerOptions.cpp
    src/App/StepTimes.cpp
    src/Chat/ChatLimit.cpp
    src/Chat/KeyedHash.cpp
    src/Chat/MailRules.cpp
    src/Chat/NearbyChat.cpp
    src/Chat/NewMessage.cpp
    src/Chat/ReportDesk.cpp
    src/Chat/Sealer.cpp
    src/Files/FileCheck.cpp
    src/Files/FileRules.cpp
    src/Files/ReadyFiles.cpp
    src/Friends/FriendBook.cpp
    src/Friends/FriendsDesk.cpp
    src/Looks/LookDesk.cpp
    src/Interest/AvatarSchedule.cpp
    src/Interest/AvatarUpdates.cpp
    src/Interest/PoseUpdates.cpp
    src/Interest/InterestGrid.cpp
    src/Interest/Stillness.cpp
    src/Inventory/InventoryPages.cpp
    src/Land/ChangedLand.cpp
    src/Land/LandOverviews.cpp
    src/Land/LandStore.cpp
    src/Land/LandStreamer.cpp
    src/Land/LandView.cpp
    src/Loose/HolderNews.cpp
    src/Neighbours/NeighbourDesk.cpp
    src/Neighbours/NeighbourPicker.cpp
    src/Ownership/AccessReader.cpp
    src/Ownership/BorderGuard.cpp
    src/Ownership/CityPlans.cpp
    src/Ownership/CityUseReader.cpp
    src/Ownership/LandNames.cpp
    src/Ownership/OwnLand.cpp
    src/Presence/ArrivalLimit.cpp
    src/Presence/Doorkeeper.cpp
    src/Presence/KeptPlaces.cpp
    src/Presence/PresenceNews.cpp
    src/Presence/PresenceView.cpp
    src/Scripting/ScriptAiAgent.cpp
    src/Scripting/ScriptAiConfig.cpp
    src/Scripting/ScriptAiTransport.cpp
    src/Scripting/ScriptAiWorker.cpp
    src/Scripting/ScriptDesk.cpp
    src/Servers/ServerMap.cpp
    src/Things/ThingFooting.cpp
    src/Things/ThingNews.cpp
    src/Things/ThingSurvey.cpp
    src/Things/ThingWalls.cpp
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
target_link_libraries(VWServer
    PUBLIC VW::Shared VW::Files VW::Land VW::Loose VW::Nature VW::Inventory VW::Scripting
    PRIVATE VW::ScanCore VW::CompilerOptions)

if(PostgreSQL_FOUND)
    target_link_libraries(VWServer PUBLIC VW::Storage)
    target_compile_definitions(VWServer PUBLIC VW_HAS_DATABASE)
endif()

find_package(OpenSSL QUIET)
if(OpenSSL_FOUND)
    target_link_libraries(VWServer PRIVATE OpenSSL::SSL OpenSSL::Crypto)
    target_compile_definitions(VWServer PRIVATE VW_HAS_OPENSSL)
endif()

add_executable(vw_server src/main.cpp)
target_link_libraries(vw_server PRIVATE VW::Server VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWServerTests
        tests/App/PlanetOptionsTest.cpp
        tests/App/ServerOptionsTest.cpp
        tests/App/StepTimesTest.cpp
        tests/Chat/ChatDeskTest.cpp
        tests/Chat/KeyedHashTest.cpp
        tests/Chat/MailDeskTest.cpp
        tests/Chat/ReportDeskTest.cpp
        tests/Chat/SealerTest.cpp
        tests/Files/BringingModelsTest.cpp
        tests/Files/BringingSkinsTest.cpp
        tests/Files/FileDeskTest.cpp
        tests/Friends/FriendsDeskTest.cpp
        tests/Looks/LookDeskTest.cpp
        tests/Interest/AvatarUpdatesTest.cpp
        tests/Interest/PoseUpdatesTest.cpp
        tests/Interest/InterestGridTest.cpp
        tests/Interest/StandingStillTest.cpp
        tests/Interest/TurnsTest.cpp
        tests/Inventory/GiftDeskTest.cpp
        tests/Inventory/InventoryDeskTest.cpp
        tests/Inventory/InventoryPagesTest.cpp
        tests/Land/ChangedLandTest.cpp
        tests/Land/LandOverviewsTest.cpp
        tests/Land/LandStoreTest.cpp
        tests/Land/LandStreamerTest.cpp
        tests/Loose/LooseDeskTest.cpp
        tests/Neighbours/FriendlyNeighboursTest.cpp
        tests/Neighbours/NeighbourDeskTest.cpp
        tests/Neighbours/NeighbourPickerTest.cpp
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
        tests/Scripting/ScriptDeskTest.cpp
        tests/Servers/ServerMapTest.cpp
        tests/Things/BuildingTest.cpp
        tests/Things/SeeingModelsTest.cpp
        tests/Things/ThingNewsTest.cpp
        tests/Things/ThingWallsTest.cpp
        tests/Things/WallDeskTest.cpp
        tests/Presence/ReturningPersonTest.cpp
        tests/Travel/ArrivalTest.cpp
        tests/Travel/OpenViewTest.cpp
        tests/Travel/TravelDeskTest.cpp
        tests/Travel/WaitingTravelsTest.cpp
        tests/Weather/WeatherStationTest.cpp
        tests/World/CrowdMapTest.cpp
        tests/World/HeightRulesTest.cpp
        tests/World/LooseInAWorldTest.cpp
        tests/World/MoveValidatorTest.cpp
        tests/World/PersonProofTest.cpp
        tests/World/ScriptIdeInAWorldTest.cpp
        tests/World/ScriptsInAWorldTest.cpp
        tests/World/SeveralServersTest.cpp
        tests/World/WorldServerTest.cpp
    )
    target_link_libraries(VWServerTests PRIVATE VW::Server VW::ScanCore VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWServerTests)
endif()

vw_show_folders()
