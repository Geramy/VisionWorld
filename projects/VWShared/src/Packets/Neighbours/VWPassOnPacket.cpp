#include <VWShared/Packets/Neighbours/VWPassOnPacket.hpp>

#include <VWSchemas/neighbours/PassOn_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

bool VWPassOnPacket::carries(ByteView frame) {
    return !frame.empty() && frame.size() <= kMaxFrameBytes &&
           frame.front() == static_cast<std::byte>(PacketId::Voice);
}

std::optional<VWPassOnPacket> VWPassOnPacket::do_parse(ByteView payload) {
    const auto header = StructPayload<wire::PassOnHeader>::read_front(payload);
    if (!header) {
        return std::nullopt;
    }
    const auto frame = payload.subspan(sizeof(wire::PassOnHeader));
    if (!carries(frame)) {
        return std::nullopt;
    }
    return VWPassOnPacket{PlayerId{header->player_id()}, ByteBuffer{frame.begin(), frame.end()}};
}

void VWPassOnPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::PassOnHeader>::append(
        wire::PassOnHeader{static_cast<std::uint64_t>(player_)}, out);
    out.insert(out.end(), frame_.begin(), frame_.end());
}

}  // namespace vw::packets
