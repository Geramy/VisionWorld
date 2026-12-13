#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <cmath>
#include <utility>

namespace vw::packets {
namespace {

using HeaderPayload = StructPayload<wire::AvatarsHeader>;
using AvatarPayload = StructPayload<wire::AvatarState>;

bool is_valid_avatar(const wire::AvatarState& avatar) {
    return is_valid(avatar.position()) && is_finite(avatar.velocity()) &&
           std::isfinite(avatar.yaw()) && std::isfinite(avatar.scale()) && avatar.scale() > 0.0F;
}

}  // namespace

VWAvatarsPacket::VWAvatarsPacket(std::uint32_t server_tick, std::vector<wire::AvatarState> avatars)
    : server_tick_(server_tick), avatars_(std::move(avatars)) {
    if (avatars_.size() > kMaxAvatars) {
        avatars_.resize(kMaxAvatars);
    }
}

std::optional<VWAvatarsPacket> VWAvatarsPacket::do_parse(ByteView payload) {
    const auto header = HeaderPayload::read_front(payload);
    if (!header || header->count() > kMaxAvatars) {
        return std::nullopt;
    }

    auto rest = payload.subspan(sizeof(wire::AvatarsHeader));
    if (rest.size() != header->count() * sizeof(wire::AvatarState)) {
        return std::nullopt;
    }

    std::vector<wire::AvatarState> avatars;
    avatars.reserve(header->count());
    for (; !rest.empty(); rest = rest.subspan(sizeof(wire::AvatarState))) {
        const auto avatar = AvatarPayload::read_front(rest);
        if (!avatar || !is_valid_avatar(*avatar)) {
            return std::nullopt;
        }
        avatars.push_back(*avatar);
    }
    return VWAvatarsPacket{header->server_tick(), std::move(avatars)};
}

void VWAvatarsPacket::do_write(ByteBuffer& out) const {
    out.reserve(out.size() + sizeof(wire::AvatarsHeader) + avatars_.size() * sizeof(wire::AvatarState));
    HeaderPayload::append({server_tick_, static_cast<std::uint16_t>(avatars_.size())}, out);
    for (const auto& avatar : avatars_) {
        AvatarPayload::append(avatar, out);
    }
}

}  // namespace vw::packets
