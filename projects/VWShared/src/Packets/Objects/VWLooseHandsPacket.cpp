#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>

#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Objects/LooseHandCheck.hpp>

#include <utility>

namespace vw::packets {

using Payload = StructPayload<wire::LooseHand>;

VWLooseHandsPacket::VWLooseHandsPacket(std::vector<wire::LooseHand> hands)
    : hands_(std::move(hands)) {
    if (hands_.size() > kMaxHands) {
        hands_.resize(kMaxHands);
    }
}

std::optional<VWLooseHandsPacket> VWLooseHandsPacket::do_parse(ByteView payload) {
    constexpr auto kSize = sizeof(wire::LooseHand);
    if (payload.empty() || payload.size() % kSize != 0 || payload.size() / kSize > kMaxHands) {
        return std::nullopt;
    }
    std::vector<wire::LooseHand> hands;
    for (auto rest = payload; !rest.empty(); rest = rest.subspan(kSize)) {
        const auto hand = Payload::read_front(rest);
        if (!hand || !LooseHandCheck::is_valid(*hand)) {
            return std::nullopt;
        }
        hands.push_back(*hand);
    }
    return VWLooseHandsPacket{std::move(hands)};
}

void VWLooseHandsPacket::do_write(ByteBuffer& out) const {
    for (const auto& hand : hands_) {
        Payload::append(hand, out);
    }
}

}  // namespace vw::packets
