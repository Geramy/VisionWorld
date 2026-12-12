#include <VWShared/Packets/Friends/VWFriendsPacket.hpp>

#include <VWSchemas/friends/Friends_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Friends/FriendWire.hpp>

#include <algorithm>

namespace vw::packets {
namespace {

std::optional<land::OwnFriend> read(const wire::Friend& row) {
    if (row.state() > static_cast<std::uint8_t>(land::FriendState::YouAsked) ||
        !FriendWire::is_valid(row.openness())) {
        return std::nullopt;
    }
    return land::OwnFriend{.person = PersonId{row.person()},
                           .name = row.name()->str(),
                           .state = land::FriendState{row.state()},
                           .openness = FriendWire::read(row.openness())};
}

}  // namespace

VWFriendsPacket::VWFriendsPacket(land::OwnFriends all) : all_(std::move(all)) {
    all_.friends.resize(std::min(all_.friends.size(), kMaxFriends));
    all_.blocked.resize(std::min(all_.blocked.size(), kMaxBlocked));
}

std::optional<VWFriendsPacket> VWFriendsPacket::do_parse(ByteView payload) {
    const auto all = TablePayload<wire::Friends>::parse(payload);
    if (!all || all->table().friends()->size() > kMaxFriends ||
        all->table().blocked()->size() > kMaxBlocked ||
        !land::is_openness(all->table().openness())) {
        return std::nullopt;
    }
    land::OwnFriends own{.friends = {},
                         .blocked = {},
                         .openness = land::Openness{all->table().openness()}};
    for (const auto* row : *all->table().friends()) {
        auto one = read(*row);
        if (!one) {
            return std::nullopt;
        }
        own.friends.push_back(std::move(*one));
    }
    for (const auto* row : *all->table().blocked()) {
        own.blocked.push_back({.person = PersonId{row->person()}, .name = row->name()->str()});
    }
    return VWFriendsPacket{std::move(own)};
}

void VWFriendsPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<flatbuffers::Offset<wire::Friend>> friends;
    for (const auto& one : all_.friends) {
        const auto name = builder.CreateString(one.name);
        friends.push_back(wire::CreateFriend(builder, static_cast<std::uint64_t>(one.person), name,
                                             static_cast<std::uint8_t>(one.state),
                                             FriendWire::write(one.openness)));
    }
    std::vector<flatbuffers::Offset<wire::Blocked>> blocked;
    for (const auto& one : all_.blocked) {
        const auto name = builder.CreateString(one.name);
        blocked.push_back(
            wire::CreateBlocked(builder, static_cast<std::uint64_t>(one.person), name));
    }
    const auto friend_rows = builder.CreateVector(friends);
    const auto blocked_rows = builder.CreateVector(blocked);
    const auto root = wire::CreateFriends(builder, friend_rows, blocked_rows,
                                          static_cast<std::uint8_t>(all_.openness));
    TablePayload<wire::Friends>::append(builder, root, out);
}

}  // namespace vw::packets
