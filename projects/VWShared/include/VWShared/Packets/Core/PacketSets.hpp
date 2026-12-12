#pragma once

#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>
#include <VWShared/Packets/Movement/VWMovePacket.hpp>
#include <VWShared/Packets/Movement/VWTravelAnswerPacket.hpp>
#include <VWShared/Packets/Movement/VWTravelRequestPacket.hpp>
#include <VWShared/Packets/Session/VWHelloPacket.hpp>
#include <VWShared/Packets/Session/VWLeavePacket.hpp>
#include <VWShared/Packets/Session/VWPersonProofPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerJoinedPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerLeftPacket.hpp>
#include <VWShared/Packets/Session/VWWelcomePacket.hpp>
#include <VWShared/Packets/Terrain/VWLandOverviewPacket.hpp>
#include <VWShared/Packets/Terrain/VWLandOverviewRequestPacket.hpp>
#include <VWShared/Packets/Terrain/VWTerrainChunkPacket.hpp>
#include <VWShared/Packets/Terrain/VWTerrainGonePacket.hpp>
#include <VWShared/Packets/Weather/VWCloudWeatherPacket.hpp>

namespace vw::packets {

/// What the server accepts from a headset.
using ServerDispatcher = PacketDispatcher<VWPersonProofPacket, VWHelloPacket, VWLeavePacket,
                                          VWMovePacket, VWTravelRequestPacket,
                                          VWLandOverviewRequestPacket>;

/// What a headset accepts from the server.
using ClientDispatcher = PacketDispatcher<VWWelcomePacket, VWPlayerJoinedPacket, VWPlayerLeftPacket,
                                          VWAvatarsPacket, VWTerrainChunkPacket, VWTerrainGonePacket,
                                          VWLandOverviewPacket, VWCloudWeatherPacket, VWTravelAnswerPacket>;

}  // namespace vw::packets
