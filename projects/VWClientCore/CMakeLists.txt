add_library(VWClientCore
    src/Net/ServerAddress.cpp
    src/World/AvatarMotion.cpp
    src/World/OtherPlayers.cpp
    src/World/OwnMovement.cpp
)
add_library(VW::ClientCore ALIAS VWClientCore)
target_include_directories(VWClientCore PUBLIC include)
target_link_libraries(VWClientCore PUBLIC VW::Shared PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWClientCoreTests
        tests/Net/ServerAddressTest.cpp
        tests/Threads/LatestValueTest.cpp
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
