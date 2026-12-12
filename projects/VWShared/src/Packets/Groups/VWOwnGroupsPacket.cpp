#include <VWShared/Packets/Groups/VWOwnGroupsPacket.hpp>

#include <VWSchemas/groups/OwnGroups_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWOwnGroupsPacket> VWOwnGroupsPacket::do_parse(ByteView payload) {
    const auto all = TablePayload<wire::OwnGroups>::parse(payload);
    if (!all || all->table().groups()->size() > kMaxGroups) {
        return std::nullopt;
    }
    std::vector<land::OwnGroup> groups;
    for (const auto* group : *all->table().groups()) {
        groups.push_back({.group = GroupId{group->group()},
                          .name = group->name()->str(),
                          .role = land::RoleId{group->role()},
                          .is_invitation = group->is_invitation()});
    }
    return VWOwnGroupsPacket{std::move(groups)};
}

void VWOwnGroupsPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<flatbuffers::Offset<wire::OwnGroup>> groups;
    for (const auto& group : groups_) {
        const auto name = builder.CreateString(group.name);
        groups.push_back(wire::CreateOwnGroup(builder, static_cast<std::uint64_t>(group.group),
                                              name, static_cast<std::uint32_t>(group.role),
                                              group.is_invitation));
    }
    const auto root = wire::CreateOwnGroups(builder, builder.CreateVector(groups));
    TablePayload<wire::OwnGroups>::append(builder, root, out);
}

}  // namespace vw::packets
