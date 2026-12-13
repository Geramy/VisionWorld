add_library(VWBot
    src/Behaviours/AnyBehaviour.cpp
    src/Behaviours/CircleBehaviour.cpp
    src/Behaviours/ShowBehaviour.cpp
    src/Behaviours/WanderBehaviour.cpp
    src/Chat/SmallTalk.cpp
    src/Crowd/BotReport.cpp
    src/Crowd/CrowdReport.cpp
    src/Crowd/ElbowRoom.cpp
    src/Crowd/Gait.cpp
    src/Crowd/HandActor.cpp
    src/Crowd/Showcase.cpp
    src/Land/LandCheck.cpp
    src/Land/LandReport.cpp
    src/Link/BadLink.cpp
    src/Link/LinkQuality.cpp
    src/Link/LinkRelay.cpp
    src/Things/SampleTable.cpp
    src/Town/Carpenter.cpp
    src/Town/HouseRooms.cpp
    src/Town/HouseShell.cpp
    src/Town/StreetThings.cpp
    src/Town/TownChanges.cpp
    src/Town/TownGround.cpp
    src/Town/TownPlan.cpp
    src/Weather/SkyCheck.cpp
)
add_library(VW::Bot ALIAS VWBot)
target_include_directories(VWBot PUBLIC include)
target_link_libraries(VWBot PUBLIC VW::ClientCore VW::ScanCore PRIVATE VW::CompilerOptions)

add_executable(vw_bot src/main.cpp)
target_link_libraries(vw_bot PRIVATE VW::Bot VW::CompilerOptions)

# Stands between any player and a server, to try out a bad connection.
add_executable(vw_bad_link src/Link/BadLinkMain.cpp)
target_link_libraries(vw_bad_link PRIVATE VW::Bot VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWBotTests
        tests/App/BotOptionsTest.cpp
        tests/Behaviours/AnyBehaviourTest.cpp
        tests/Chat/ChatStoryTest.cpp
        tests/Chat/MailStoryTest.cpp
        tests/Chat/SmallTalkTest.cpp
        tests/Crowd/BotReportTest.cpp
        tests/Crowd/BotTest.cpp
        tests/Crowd/ElbowRoomTest.cpp
        tests/Crowd/GaitTest.cpp
        tests/Crowd/HandActorTest.cpp
        tests/Crowd/OverThePoleTest.cpp
        tests/Crowd/PictureLogTest.cpp
        tests/Crowd/ShowcaseTest.cpp
        tests/Crowd/SmoothWalkTest.cpp
        tests/Crowd/WatchedCrowdTest.cpp
        tests/Friends/FriendMakerTest.cpp
        tests/Friends/FriendStoryTest.cpp
        tests/Friends/RemovalStoryTest.cpp
        tests/Friends/SuspensionTest.cpp
        tests/Inventory/GiftStoryTest.cpp
        tests/Land/LandCheckTest.cpp
        tests/Link/BadLinkTest.cpp
        tests/Link/BadLinkWorldTest.cpp
        tests/Link/LinkRelayTest.cpp
        tests/Ownership/LandStoryTest.cpp
        tests/Things/ModelStoryTest.cpp
        tests/Things/ThingArrivalTest.cpp
        tests/Things/ThingStoryTest.cpp
        tests/Town/TownChangesTest.cpp
        tests/Town/TownPlanTest.cpp
        tests/Town/TownStoryTest.cpp
        tests/Town/TownWalkTest.cpp
        tests/Voice/EchoTest.cpp
        tests/Voice/VoiceStoryTest.cpp
    )
    target_link_libraries(VWBotTests
        PRIVATE VW::Bot VW::Server VW::Voice VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWBotTests)

    # Believes everyone, so it must never be installed.
    add_executable(vw_trusting_server tests/Ownership/TrustingServerMain.cpp)
    target_link_libraries(vw_trusting_server PRIVATE VW::Server VW::CompilerOptions)
    add_executable(vw_land_load tests/Speed/LandLoadMain.cpp)
    target_link_libraries(vw_land_load PRIVATE VW::Bot VW::Server VW::CompilerOptions)
    add_executable(vw_town tests/Town/TownMain.cpp)
    target_link_libraries(vw_town PRIVATE VW::Bot VW::CompilerOptions)
    add_executable(vw_story tests/Story/StoryMain.cpp)
    target_link_libraries(vw_story PRIVATE VW::Bot VW::CompilerOptions)
endif()

vw_show_folders()
