#include <VWShared/Packets/Land/VWLandRequestPacket.hpp>

#include <VWSchemas/land/LandRequest_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

namespace vw::packets {
namespace {

using Deed = std::optional<land::LandRequest>;

Deed read(const wire::LandRequest& request) {
    switch (request.deed_type()) {
        case wire::LandDeed::ClaimCity: {
            const auto& claim = *request.deed_as_ClaimCity();
            const auto place = LandWire::read(*claim.place());
            return place ? Deed{land::ClaimCity{.place = *place, .name = claim.name()->str()}}
                         : std::nullopt;
        }
        case wire::LandDeed::SplitArea: {
            const auto& split = *request.deed_as_SplitArea();
            return land::SplitArea{.area = AreaId{split.area()},
                                   .piece = LandWire::read(*split.piece())};
        }
        case wire::LandDeed::MergeAreas: {
            const auto& merge = *request.deed_as_MergeAreas();
            return land::MergeAreas{.area = AreaId{merge.area()}, .other = AreaId{merge.other()}};
        }
        case wire::LandDeed::GiveArea: {
            const auto& give = *request.deed_as_GiveArea();
            return land::GiveArea{.area = AreaId{give.area()}, .to = LandWire::read(*give.to())};
        }
        case wire::LandDeed::SetRoad: {
            const auto& road = *request.deed_as_SetRoad();
            return land::SetRoad{.area = AreaId{road.area()}, .is_road = road.is_road()};
        }
        case wire::LandDeed::GiveRight: {
            const auto& right = *request.deed_as_GiveRight();
            const auto to = LandWire::read(*right.to());
            return to ? Deed{land::GiveRight{
                            .area = AreaId{right.area()},
                            .to = *to,
                            .grant = {.actions = land::ActionSet::from_bits(right.actions()),
                                      .term = LandWire::read_term(right.until())}}}
                      : std::nullopt;
        }
        case wire::LandDeed::BanPerson: {
            const auto& ban = *request.deed_as_BanPerson();
            return land::BanPerson{.area = AreaId{ban.area()},
                                   .person = PersonId{ban.person()},
                                   .term = LandWire::read_term(ban.until())};
        }
        case wire::LandDeed::UnbanPerson: {
            const auto& unban = *request.deed_as_UnbanPerson();
            return land::UnbanPerson{.area = AreaId{unban.area()},
                                     .person = PersonId{unban.person()}};
        }
        case wire::LandDeed::RenameCity: {
            const auto& rename = *request.deed_as_RenameCity();
            return land::RenameCity{.area = AreaId{rename.area()}, .name = rename.name()->str()};
        }
        case wire::LandDeed::LetGo:
            return land::LetGo{.area = AreaId{request.deed_as_LetGo()->area()}};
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
        return wire::CreateLandRequest(builder, request, wire::LandDeedTraits<Table>::enum_value,
                                       deed.Union());
    }

    auto operator()(const land::ClaimCity& claim) const {
        const auto name = builder.CreateString(claim.name);
        const auto place = LandWire::write(claim.place);
        return finish(wire::CreateClaimCity(builder, &place, name));
    }
    auto operator()(const land::SplitArea& split) const {
        const auto piece = LandWire::write(split.piece);
        return finish(wire::CreateSplitArea(builder, number(split.area), &piece));
    }
    auto operator()(const land::MergeAreas& merge) const {
        return finish(wire::CreateMergeAreas(builder, number(merge.area), number(merge.other)));
    }
    auto operator()(const land::GiveArea& give) const {
        const auto to = LandWire::write(give.to);
        return finish(wire::CreateGiveArea(builder, number(give.area), &to));
    }
    auto operator()(const land::SetRoad& road) const {
        return finish(wire::CreateSetRoad(builder, number(road.area), road.is_road));
    }
    auto operator()(const land::GiveRight& right) const {
        const auto to = LandWire::write(right.to);
        return finish(wire::CreateGiveRight(builder, number(right.area), &to,
                                            right.grant.actions.bits(),
                                            LandWire::write(right.grant.term)));
    }
    auto operator()(const land::BanPerson& ban) const {
        return finish(wire::CreateBanPerson(builder, number(ban.area), number(ban.person),
                                            LandWire::write(ban.term)));
    }
    auto operator()(const land::UnbanPerson& unban) const {
        return finish(wire::CreateUnbanPerson(builder, number(unban.area), number(unban.person)));
    }
    auto operator()(const land::RenameCity& rename) const {
        const auto name = builder.CreateString(rename.name);
        return finish(wire::CreateRenameCity(builder, number(rename.area), name));
    }
    auto operator()(const land::LetGo& let_go) const {
        return finish(wire::CreateLetGo(builder, number(let_go.area)));
    }

    flatbuffers::FlatBufferBuilder& builder;
    std::uint32_t request;
};

}  // namespace

std::optional<VWLandRequestPacket> VWLandRequestPacket::do_parse(ByteView payload) {
    const auto request = TablePayload<wire::LandRequest>::parse(payload);
    auto deed = request ? read(request->table()) : std::nullopt;
    return deed ? std::optional{VWLandRequestPacket{request->table().request(), std::move(*deed)}}
                : std::nullopt;
}

void VWLandRequestPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto root = std::visit(Writer{builder, request_}, deed_);
    TablePayload<wire::LandRequest>::append(builder, root, out);
}

}  // namespace vw::packets
