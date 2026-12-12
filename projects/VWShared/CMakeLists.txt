add_library(VWShared
    src/Core/CommandLine.cpp
    src/Core/StopSignal.cpp
    src/Core/TickClock.cpp
    src/Core/WorldPosition.cpp
    src/Net/LoopbackNetwork.cpp
    src/Net/LoopbackTransport.cpp
    src/Packets/Movement/VWAvatarsPacket.cpp
    src/Packets/Session/VWHelloPacket.cpp
    src/Packets/Movement/VWMovePacket.cpp
    src/Packets/Session/VWPlayerJoinedPacket.cpp
    src/Packets/Session/VWPlayerLeftPacket.cpp
    src/Packets/Session/VWWelcomePacket.cpp
)
add_library(VW::Shared ALIAS VWShared)
target_include_directories(VWShared PUBLIC include)
target_link_libraries(VWShared PUBLIC VW::Schemas PRIVATE VW::CompilerOptions)
target_compile_features(VWShared PUBLIC cxx_std_20)

if(VW_BUILD_TESTS)
    add_executable(VWSharedTests
        tests/Core/CommandLineTest.cpp
        tests/Core/TickClockTest.cpp
        tests/Core/WorldPositionTest.cpp
        tests/Net/LoopbackTransportTest.cpp
        tests/Packets/Core/PacketDispatcherTest.cpp
        tests/Packets/Session/VWHelloPacketTest.cpp
        tests/Packets/Movement/VWAvatarsPacketTest.cpp
        tests/Packets/Movement/VWMovePacketTest.cpp
        tests/Packets/Session/VWPlayerPresencePacketsTest.cpp
        tests/Packets/Session/VWWelcomePacketTest.cpp
    )
    target_link_libraries(VWSharedTests PRIVATE VW::Shared VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWSharedTests)
endif()
