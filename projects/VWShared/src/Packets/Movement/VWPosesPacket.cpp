#include <VWShared/Packets/Movement/VWPosesPacket.hpp>

#include <VWShared/Avatar/CoarsePoseWire.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <utility>

namespace vw::packets {

using HeaderPayload = StructPayload<wire::PosesHeader>;
using CoarsePayload = StructPayload<wire::CoarsePose>;

VWPosesPacket::VWPosesPacket(std::uint32_t server_tick, std::vector<wire::CoarsePose> poses)
    : server_tick_(server_tick), poses_(std::move(poses)) {
    if (poses_.size() > kMaxPoses) {
        poses_.resize(kMaxPoses);
    }
}

std::optional<VWPosesPacket> VWPosesPacket::do_parse(ByteView payload) {
    const auto header = HeaderPayload::read_front(payload);
    if (!header || header->count() > kMaxPoses) {
        return std::nullopt;
    }
    auto rest = payload.subspan(sizeof(wire::PosesHeader));
    if (rest.size() != header->count() * sizeof(wire::CoarsePose)) {
        return std::nullopt;
    }
    std::vector<wire::CoarsePose> poses;
    poses.reserve(header->count());
    for (; !rest.empty(); rest = rest.subspan(sizeof(wire::CoarsePose))) {
        const auto pose = CoarsePayload::read_front(rest);
        if (!pose || !avatar::CoarsePoseWire::read(*pose)) {
            return std::nullopt;
        }
        poses.push_back(*pose);
    }
    return VWPosesPacket{header->server_tick(), std::move(poses)};
}

void VWPosesPacket::do_write(ByteBuffer& out) const {
    out.reserve(out.size() + sizeof(wire::PosesHeader) + poses_.size() * sizeof(wire::CoarsePose));
    HeaderPayload::append({server_tick_, static_cast<std::uint16_t>(poses_.size())}, out);
    for (const auto& pose : poses_) {
        CoarsePayload::append(pose, out);
    }
}

}  // namespace vw::packets
