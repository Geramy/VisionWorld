#pragma once

#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Movement/VWMovePacket.hpp>
#include <VWShared/Packets/Session/VWHelloPacket.hpp>
#include <VWShared/Packets/Session/VWWelcomePacket.hpp>

namespace vw::packets {

/// What the server accepts from a headset.
using ServerDispatcher = PacketDispatcher<VWHelloPacket, VWMovePacket>;

/// What a headset accepts from the server.
using ClientDispatcher = PacketDispatcher<VWWelcomePacket>;

}  // namespace vw::packets
