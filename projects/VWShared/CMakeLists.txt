add_library(VWShared
    src/Core/CommandLine.cpp
    src/Core/OpenFileLimit.cpp
    src/Core/StopSignal.cpp
    src/Core/TickClock.cpp
    src/Core/WorldPosition.cpp
    src/Net/Datagram.cpp
    src/Net/FrameReader.cpp
    src/Net/LinkHandshake.cpp
    src/Net/LinkTable.cpp
    src/Net/LoopbackNetwork.cpp
    src/Net/LoopbackTransport.cpp
    src/Net/Socket.cpp
    src/Net/SocketAddress.cpp
    src/Net/SocketTransport.cpp
    src/Net/TcpConnection.cpp
    src/Net/TcpListener.cpp
    src/Net/UdpSocket.cpp
    src/Net/UdpTicket.cpp
    src/Packets/Movement/VWAvatarsPacket.cpp
    src/Packets/Session/VWHelloPacket.cpp
    src/Packets/Movement/VWMovePacket.cpp
    src/Packets/Session/VWPlayerJoinedPacket.cpp
    src/Packets/Session/VWPlayerLeftPacket.cpp
    src/Packets/Session/VWWelcomePacket.cpp
    src/Packets/Terrain/VWTerrainChunkPacket.cpp
    src/Packets/Terrain/VWTerrainGonePacket.cpp
    src/Packets/Transport/VWUdpTicketPacket.cpp
    src/Packets/Weather/VWCloudWeatherPacket.cpp
    src/Terrain/HeightCodec.cpp
    src/Terrain/TerrainChunk.cpp
    src/Terrain/TerrainChunkId.cpp
    src/Terrain/TerrainMap.cpp
    src/Weather/CloudWeather.cpp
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
        tests/Net/FrameReaderTest.cpp
        tests/Net/LoopbackTransportTest.cpp
        tests/Net/SocketAddressTest.cpp
        tests/Net/SocketTransportHostileTest.cpp
        tests/Net/SocketTransportLossTest.cpp
        tests/Net/SocketTransportTest.cpp
        tests/Packets/Core/PacketDispatcherTest.cpp
        tests/Packets/Session/VWHelloPacketTest.cpp
        tests/Packets/Movement/VWAvatarsPacketTest.cpp
        tests/Packets/Movement/VWMovePacketTest.cpp
        tests/Packets/Session/VWPlayerPresencePacketsTest.cpp
        tests/Packets/Session/VWWelcomePacketTest.cpp
        tests/Packets/Terrain/VWTerrainChunkPacketTest.cpp
        tests/Packets/Transport/TransportPacketsTest.cpp
        tests/Packets/Weather/VWCloudWeatherPacketTest.cpp
        tests/Terrain/HeightCodecTest.cpp
        tests/Terrain/TerrainChunkIdTest.cpp
        tests/Terrain/TerrainMapTest.cpp
        tests/Weather/CloudWeatherTest.cpp
    )
    target_link_libraries(VWSharedTests PRIVATE VW::Shared VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWSharedTests)
endif()
