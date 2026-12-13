#include <VWShared/Packets/Neighbours/VWNeighboursPacket.hpp>

#include <VWShared/Packets/Neighbours/PlayerList.hpp>

#include <algorithm>
#include <utility>

namespace vw::packets {

VWNeighboursPacket::VWNeighboursPacket(std::vector<PlayerId> players)
    : players_(std::move(players)) {
    players_.resize(std::min(players_.size(), net::Neighbour::kMost));
}

std::optional<VWNeighboursPacket> VWNeighboursPacket::do_parse(ByteView payload) {
    auto players = PlayerList::read(payload);
    return players ? std::optional{VWNeighboursPacket{*std::move(players)}} : std::nullopt;
}

void VWNeighboursPacket::do_write(ByteBuffer& out) const {
    PlayerList::append(players_, out);
}

}  // namespace vw::packets
