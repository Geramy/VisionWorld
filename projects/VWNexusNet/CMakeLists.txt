add_library(VWNexusNet
    src/App/CoreFile.cpp
    src/App/Housekeeping.cpp
    src/Desk/CodeClerk.cpp
    src/Desk/CodeDesk.cpp
    src/Desk/CodePlaces.cpp
    src/Desk/DeskClient.cpp
    src/Desk/DeskServer.cpp
    src/Desk/DeskSettings.cpp
    src/Desk/DeskVisit.cpp
    src/Desk/Neighbourhood.cpp
    src/Desk/TlsIdentity.cpp
    src/Group/BanList.cpp
    src/Group/GroupLookup.cpp
    src/Group/GroupOwner.cpp
    src/Group/MachineGroup.cpp
    src/Group/MachineView.cpp
    src/Group/WorldRoad.cpp
    src/Group/WorldDoor.cpp
    src/Group/WorldGroup.cpp
    src/Identity/FileIdentity.cpp
    src/Identity/KeychainIdentity.cpp
    src/Identity/OwnerCertificate.cpp
    src/Identity/PersonSecret.cpp
    src/Identity/PersonSignature.cpp
    src/Identity/PublicKey.cpp
    src/Identity/WorldBadge.cpp
    src/Identity/WorldSignature.cpp
    src/Keeper/CertificateErrand.cpp
    src/Keeper/GroupKeeper.cpp
    src/Keeper/KeeperClient.cpp
    src/Keeper/KeeperLicence.cpp
    src/Keeper/KeeperRequest.cpp
    src/Keeper/KeeperRights.cpp
    src/Keeper/KeeperServer.cpp
    src/Keeper/LocalSocket.cpp
    src/Keeper/LocalTalk.cpp
    src/Keeper/MachineKeeper.cpp
    src/Keeper/MachineList.cpp
    src/Keeper/WorldRegister.cpp
    src/Neighbours/IntroductionLetter.cpp
    src/Neighbours/StraightLink.cpp
    src/Neighbours/StraightWays.cpp
    src/Net/DeviceDirectory.cpp
    src/Net/NetworkMemory.cpp
    src/Net/NetworkSeal.cpp
    src/Net/NexusDatagrams.cpp
    src/Net/NexusLog.cpp
    src/Net/NexusSession.cpp
    src/Net/NexusTransport.cpp
    src/Net/PatientJoin.cpp
    src/Net/RootCertificates.cpp
    src/Net/TunnelAddress.cpp
)
add_library(VW::NexusNet ALIAS VWNexusNet)
target_include_directories(VWNexusNet PUBLIC include)
target_link_libraries(VWNexusNet
    PUBLIC VW::NexusSdk VW::ClientCore
    PRIVATE VW::CompilerOptions)
if(APPLE)
    target_sources(VWNexusNet PRIVATE src/Identity/SharedKeychain.cpp)
    target_link_libraries(VWNexusNet
        PRIVATE "-framework CoreFoundation" "-framework Security")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "visionOS")
    return()
endif()

add_executable(vw_server_nexus src/App/WorldServerMain.cpp)
target_link_libraries(vw_server_nexus PRIVATE VW::NexusNet VW::Server VW::CompilerOptions)

add_executable(vw_keeper src/App/KeeperMain.cpp)
target_link_libraries(vw_keeper PRIVATE VW::NexusNet VW::CompilerOptions)

add_executable(vw_keeper_ask src/App/KeeperAskMain.cpp)
target_link_libraries(vw_keeper_ask PRIVATE VW::NexusNet VW::CompilerOptions)

add_executable(vw_machine src/App/MachineMain.cpp)
target_link_libraries(vw_machine PRIVATE VW::NexusNet VW::CompilerOptions)

add_executable(vw_desk src/App/DeskMain.cpp)
target_link_libraries(vw_desk PRIVATE VW::NexusNet VW::CompilerOptions)

add_executable(vw_bot_nexus src/App/NexusBotMain.cpp)
target_link_libraries(vw_bot_nexus PRIVATE VW::NexusNet VW::Bot VW::CompilerOptions)

add_executable(vw_town_nexus src/App/NexusTownMain.cpp)
target_link_libraries(vw_town_nexus PRIVATE VW::NexusNet VW::Bot VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_library(VWStandInNetwork
        tests/Network/StandInNetwork.cpp
        tests/Network/StandInTree.cpp
        tests/Network/StandInTreeRoutes.cpp
    )
    target_include_directories(VWStandInNetwork PUBLIC tests/Network)
    target_link_libraries(VWStandInNetwork PUBLIC VW::NexusNet PRIVATE VW::CompilerOptions)

    add_executable(vw_test_network tests/Network/StandInNetworkMain.cpp)
    target_link_libraries(vw_test_network PRIVATE VWStandInNetwork VW::CompilerOptions)

    add_executable(vw_test_player tests/Network/TestPlayerMain.cpp)
    target_link_libraries(vw_test_player PRIVATE VW::NexusNet VW::Bot VW::CompilerOptions)

    add_executable(vw_test_talker tests/Network/TestTalkerMain.cpp)
    target_link_libraries(vw_test_talker PRIVATE VW::NexusNet VW::Bot VW::CompilerOptions)

    add_executable(VWNexusNetTests
        tests/Desk/CodeDeskTest.cpp
        tests/Desk/CodePlacesTest.cpp
        tests/Desk/DeskServerTest.cpp
        tests/Desk/DeskSettingsTest.cpp
        tests/Desk/NeighbourhoodTest.cpp
        tests/Desk/SlowGuests.cpp
        tests/Desk/SlowGuestsTest.cpp
        tests/Group/BanListTest.cpp
        tests/Group/ComingBackTest.cpp
        tests/Group/GroupLookupTest.cpp
        tests/Group/MachineGroupTest.cpp
        tests/Group/MachineKeeperTest.cpp
        tests/Group/SpareKeeperTest.cpp
        tests/Group/StrangerTest.cpp
        tests/Group/WorldGroupTest.cpp
        tests/Group/WorldPlacementTest.cpp
        tests/Identity/FileIdentityTest.cpp
        tests/Identity/OwnerCertificateTest.cpp
        tests/Identity/PersonKeyringTest.cpp
        tests/Identity/PersonSecretTest.cpp
        tests/Identity/PersonSignatureTest.cpp
        tests/Identity/PublicKeyTest.cpp
        tests/Identity/WorldSignatureTest.cpp
        tests/Keeper/CertificateAgeTest.cpp
        tests/Keeper/KeeperServerTest.cpp
        tests/Keeper/LateWritingTest.cpp
        tests/Keeper/WorldRegisterTest.cpp
        tests/Neighbours/IntroductionLetterTest.cpp
        tests/Neighbours/IntroductionTest.cpp
        tests/Neighbours/StraightWaysTest.cpp
        tests/Neighbours/StrangersTest.cpp
        tests/Net/DeadSocketTest.cpp
        tests/Net/DeviceDirectoryTest.cpp
        tests/Net/LoginChallengeTest.cpp
        tests/Net/NetworkMemoryTest.cpp
        tests/Net/NetworkSealTest.cpp
        tests/Net/NexusSessionTest.cpp
        tests/Net/RootCertificatesTest.cpp
        tests/Net/TunnelAddressTest.cpp
    )
    target_include_directories(VWNexusNetTests PRIVATE tests/Support)
    target_link_libraries(VWNexusNetTests
        PRIVATE VWStandInNetwork VW::Server VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWNexusNetTests)

    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME Nexus.ServerAndBots
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tests/Network/nexus_check.py"
                "$<TARGET_FILE:vw_test_network>" "$<TARGET_FILE:vw_keeper>"
                "$<TARGET_FILE:vw_desk>" "$<TARGET_FILE:vw_server_nexus>"
                "$<TARGET_FILE:vw_bot_nexus>")
    add_test(NAME Nexus.PlayersComeBack
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tests/Network/returning_check.py"
                "$<TARGET_FILE:vw_test_network>" "$<TARGET_FILE:vw_keeper>"
                "$<TARGET_FILE:vw_desk>" "$<TARGET_FILE:vw_server_nexus>"
                "$<TARGET_FILE:vw_test_player>")
    add_test(NAME Nexus.PlayersNeverGetStuck
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tests/Network/stuck_check.py"
                "$<TARGET_FILE:vw_test_network>" "$<TARGET_FILE:vw_keeper>"
                "$<TARGET_FILE:vw_desk>" "$<TARGET_FILE:vw_server_nexus>"
                "$<TARGET_FILE:vw_test_player>")
    add_test(NAME Nexus.FriendsTalkStraight
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tests/Network/talking_check.py"
                "$<TARGET_FILE:vw_test_network>" "$<TARGET_FILE:vw_keeper>"
                "$<TARGET_FILE:vw_desk>" "$<TARGET_FILE:vw_server_nexus>"
                "$<TARGET_FILE:vw_test_talker>")
endif()

vw_show_folders()
