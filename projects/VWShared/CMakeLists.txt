add_library(VWShared
    src/Net/LoopbackTransport.cpp
    src/Packets/Session/VWHelloPacket.cpp
    src/Packets/Movement/VWMovePacket.cpp
    src/Packets/Session/VWWelcomePacket.cpp
)
add_library(VW::Shared ALIAS VWShared)
target_include_directories(VWShared PUBLIC include)
target_link_libraries(VWShared PUBLIC VW::Schemas PRIVATE VW::CompilerOptions)
target_compile_features(VWShared PUBLIC cxx_std_20)

if(VW_BUILD_TESTS)
    add_executable(VWSharedTests
        tests/Net/LoopbackTransportTest.cpp
        tests/Packets/Core/PacketDispatcherTest.cpp
        tests/Packets/Session/VWHelloPacketTest.cpp
        tests/Packets/Movement/VWMovePacketTest.cpp
        tests/Packets/Session/VWWelcomePacketTest.cpp
    )
    target_link_libraries(VWSharedTests PRIVATE VW::Shared VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWSharedTests)
endif()
