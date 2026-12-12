#include <VWShared/Packets/Groups/VWGroupRequestPacket.hpp>

#include <VWSchemas/groups/GroupRequest_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {
namespace {

std::optional<land::GroupRequest> read(const wire::GroupRequest& request) {
    switch (request.deed_type()) {
        case wire::GroupDeed::FoundGroup:
            return land::FoundGroup{.name = request.deed_as_FoundGroup()->name()->str()};
        case wire::GroupDeed::InvitePerson: {
            const auto& invite = *request.deed_as_InvitePerson();
            return land::InvitePerson{.group = GroupId{invite.group()},
                                      .person = PersonId{invite.person()}};
        }
        case wire::GroupDeed::JoinGroup:
            return land::JoinGroup{.group = GroupId{request.deed_as_JoinGroup()->group()}};
        case wire::GroupDeed::RemoveMember: {
            const auto& remove = *request.deed_as_RemoveMember();
            return land::RemoveMember{.group = GroupId{remove.group()},
                                      .person = PersonId{remove.person()}};
        }
        case wire::GroupDeed::AssignRole: {
            const auto& assign = *request.deed_as_AssignRole();
            return land::AssignRole{.group = GroupId{assign.group()},
                                    .person = PersonId{assign.person()},
                                    .role = land::RoleId{assign.role()}};
        }
        case wire::GroupDeed::DissolveGroup:
            return land::DissolveGroup{.group = GroupId{request.deed_as_DissolveGroup()->group()}};
        default:
            return std::nullopt;
    }
}

struct Writer {
    template <typename Id>
    static std::uint64_t number(Id id) {
        return static_cast<std::uint64_t>(id);
    }

    template <typename Table>
    [[nodiscard]] auto finish(flatbuffers::Offset<Table> deed) const {
        return wire::CreateGroupRequest(builder, request, wire::GroupDeedTraits<Table>::enum_value,
                                        deed.Union());
    }

    auto operator()(const land::FoundGroup& found) const {
        return finish(wire::CreateFoundGroup(builder, builder.CreateString(found.name)));
    }
    auto operator()(const land::InvitePerson& invite) const {
        return finish(
            wire::CreateInvitePerson(builder, number(invite.group), number(invite.person)));
    }
    auto operator()(const land::JoinGroup& join) const {
        return finish(wire::CreateJoinGroup(builder, number(join.group)));
    }
    auto operator()(const land::RemoveMember& remove) const {
        return finish(
            wire::CreateRemoveMember(builder, number(remove.group), number(remove.person)));
    }
    auto operator()(const land::AssignRole& assign) const {
        return finish(wire::CreateAssignRole(builder, number(assign.group), number(assign.person),
                                             static_cast<std::uint32_t>(assign.role)));
    }
    auto operator()(const land::DissolveGroup& dissolve) const {
        return finish(wire::CreateDissolveGroup(builder, number(dissolve.group)));
    }

    flatbuffers::FlatBufferBuilder& builder;
    std::uint32_t request;
};

}  // namespace

std::optional<VWGroupRequestPacket> VWGroupRequestPacket::do_parse(ByteView payload) {
    const auto request = TablePayload<wire::GroupRequest>::parse(payload);
    auto deed = request ? read(request->table()) : std::nullopt;
    return deed ? std::optional{VWGroupRequestPacket{request->table().request(), std::move(*deed)}}
                : std::nullopt;
}

void VWGroupRequestPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto root = std::visit(Writer{builder, request_}, deed_);
    TablePayload<wire::GroupRequest>::append(builder, root, out);
}

}  // namespace vw::packets
