#include <VWShared/Packets/Friends/VWFriendRequestPacket.hpp>

#include <VWSchemas/friends/FriendRequest_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Friends/FriendWire.hpp>

namespace vw::packets {
namespace {

std::optional<land::FriendRequest> read(const wire::FriendRequest& request) {
    switch (request.deed_type()) {
        case wire::FriendDeed::AskFriend:
            return land::AskFriend{.person = PersonId{request.deed_as_AskFriend()->person()}};
        case wire::FriendDeed::EndFriendship:
            return land::EndFriendship{
                .person = PersonId{request.deed_as_EndFriendship()->person()}};
        case wire::FriendDeed::BlockPerson: {
            const auto& block = *request.deed_as_BlockPerson();
            return land::BlockPerson{.person = PersonId{block.person()},
                                     .name = block.name()->str()};
        }
        case wire::FriendDeed::UnblockPerson:
            return land::UnblockPerson{
                .person = PersonId{request.deed_as_UnblockPerson()->person()}};
        case wire::FriendDeed::OpenToFriend: {
            const auto& open = *request.deed_as_OpenToFriend();
            return FriendWire::is_valid(open.openness())
                       ? std::optional{land::FriendRequest{
                             land::OpenToFriend{.person = PersonId{open.person()},
                                                .openness = FriendWire::read(open.openness())}}}
                       : std::nullopt;
        }
        case wire::FriendDeed::OpenToFriends: {
            const auto openness = request.deed_as_OpenToFriends()->openness();
            return land::is_openness(openness)
                       ? std::optional{land::FriendRequest{
                             land::OpenToFriends{.openness = land::Openness{openness}}}}
                       : std::nullopt;
        }
        case wire::FriendDeed::RemoveMe: {
            const auto heir = request.deed_as_RemoveMe()->heir();
            return land::RemoveMe{.heir = heir ? std::optional{PersonId{*heir}} : std::nullopt};
        }
        default:
            return std::nullopt;
    }
}

struct Writer {
    template <typename Table>
    [[nodiscard]] auto finish(flatbuffers::Offset<Table> deed) const {
        return wire::CreateFriendRequest(builder, request,
                                         wire::FriendDeedTraits<Table>::enum_value, deed.Union());
    }

    auto operator()(const land::AskFriend& ask) const {
        return finish(wire::CreateAskFriend(builder, static_cast<std::uint64_t>(ask.person)));
    }
    auto operator()(const land::EndFriendship& end) const {
        return finish(wire::CreateEndFriendship(builder, static_cast<std::uint64_t>(end.person)));
    }
    auto operator()(const land::BlockPerson& block) const {
        const auto name = builder.CreateString(block.name);
        return finish(
            wire::CreateBlockPerson(builder, static_cast<std::uint64_t>(block.person), name));
    }
    auto operator()(const land::UnblockPerson& unblock) const {
        return finish(
            wire::CreateUnblockPerson(builder, static_cast<std::uint64_t>(unblock.person)));
    }
    auto operator()(const land::OpenToFriend& open) const {
        return finish(wire::CreateOpenToFriend(builder, static_cast<std::uint64_t>(open.person),
                                               FriendWire::write(open.openness)));
    }
    auto operator()(const land::OpenToFriends& open) const {
        return finish(wire::CreateOpenToFriends(builder, FriendWire::write(open.openness)));
    }
    auto operator()(const land::RemoveMe& remove) const {
        const auto heir = remove.heir
                              ? flatbuffers::Optional{static_cast<std::uint64_t>(*remove.heir)}
                              : flatbuffers::nullopt;
        return finish(wire::CreateRemoveMe(builder, heir));
    }

    flatbuffers::FlatBufferBuilder& builder;
    std::uint32_t request;
};

}  // namespace

std::optional<VWFriendRequestPacket> VWFriendRequestPacket::do_parse(ByteView payload) {
    const auto request = TablePayload<wire::FriendRequest>::parse(payload);
    auto deed = request ? read(request->table()) : std::nullopt;
    return deed ? std::optional{VWFriendRequestPacket{request->table().request(), std::move(*deed)}}
                : std::nullopt;
}

void VWFriendRequestPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto root = std::visit(Writer{builder, request_}, deed_);
    TablePayload<wire::FriendRequest>::append(builder, root, out);
}

}  // namespace vw::packets
