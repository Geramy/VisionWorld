add_library(VWClientCore
    src/Menu/WindowKeeper.cpp
    src/Map/MapLens.cpp
    src/Map/MapMarks.cpp
    src/Map/MapSheet.cpp
    src/Movement/Heading.cpp
    src/Movement/PinchControls.cpp
    src/Movement/PinchTracker.cpp
    src/Movement/RoomPlacement.cpp
    src/Movement/StickControls.cpp
    src/Net/ServerAddress.cpp
    src/Net/TroubleWatch.cpp
    src/Timing/FrameTally.cpp
    src/View/HeadFollower.cpp
    src/Weather/SharedSky.cpp
    src/Timing/ServerClock.cpp
    src/Weather/ReceivedWeather.cpp
    src/World/AvatarMotion.cpp
    src/World/OtherPlayers.cpp
    src/World/OwnMovement.cpp
)
add_library(VW::ClientCore ALIAS VWClientCore)
target_include_directories(VWClientCore PUBLIC include)
target_link_libraries(VWClientCore PUBLIC VW::Shared PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWClientCoreTests
        tests/Menu/WindowKeeperTest.cpp
        tests/Map/MapLensTest.cpp
        tests/Map/MapMarksTest.cpp
        tests/Map/MapSheetTest.cpp
        tests/Movement/EvenWalkTest.cpp
        tests/Movement/HeadingTest.cpp
        tests/Movement/PinchControlsTest.cpp
        tests/Movement/PinchTrackerTest.cpp
        tests/Movement/RoomPlacementTest.cpp
        tests/Movement/StickControlsTest.cpp
        tests/Movement/WalkerTest.cpp
        tests/Net/BackoffTest.cpp
        tests/Net/ServerAddressTest.cpp
        tests/Net/TroubleWatchTest.cpp
        tests/Threads/LatestValueTest.cpp
        tests/Timing/FrameTallyTest.cpp
        tests/View/HeadFollowerTest.cpp
        tests/Weather/SharedSkyTest.cpp
        tests/Timing/ServerClockTest.cpp
        tests/Weather/ReceivedWeatherTest.cpp
        tests/World/AvatarMotionTest.cpp
        tests/World/OtherPlayersTest.cpp
        tests/World/OwnMovementTest.cpp
        tests/World/WorldClientTest.cpp
        tests/World/WorldVisitTest.cpp
    )
    target_link_libraries(VWClientCoreTests
        PRIVATE VW::ClientCore VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWClientCoreTests)
endif()
