#pragma once

#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>
#include <VWShared/Packets/Movement/VWMovePacket.hpp>
#include <VWShared/Packets/Session/VWHelloPacket.hpp>
#include <VWShared/Packets/Session/VWLeavePacket.hpp>
#include <VWShared/Packets/Session/VWPlayerJoinedPacket.hpp>
#include <VWShared/Packets/Session/VWPlayerLeftPacket.hpp>
#include <VWShared/Packets/Session/VWWelcomePacket.hpp>

namespace vw::packets {

/// What the server accepts from a headset.
using ServerDispatcher = PacketDispatcher<VWHelloPacket, VWLeavePacket, VWMovePacket>;

/// What a headset accepts from the server.
using ClientDispatcher = PacketDispatcher<VWWelcomePacket, VWPlayerJoinedPacket, VWPlayerLeftPacket,
                                          VWAvatarsPacket>;

}  // namespace vw::packets
