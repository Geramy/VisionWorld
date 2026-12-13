#include <VWShared/Packets/Objects/VWLooseMovesPacket.hpp>

#include <VWShared/Packets/Core/StructPayload.hpp>

#include <utility>

namespace vw::packets {

using HeaderPayload = StructPayload<wire::LooseMovesHeader>;
using MovePayload = StructPayload<wire::LooseMove>;

VWLooseMovesPacket::VWLooseMovesPacket(std::uint32_t server_tick, const globe::Place& origin,
                                       std::vector<wire::LooseMove> moves)
    : server_tick_(server_tick), origin_(origin), moves_(std::move(moves)) {
    if (moves_.size() > kMaxMoves) {
        moves_.resize(kMaxMoves);
    }
}

std::optional<VWLooseMovesPacket> VWLooseMovesPacket::do_parse(ByteView payload) {
    const auto header = HeaderPayload::read_front(payload);
    if (!header || header->count() > kMaxMoves) {
        return std::nullopt;
    }
    const globe::Place origin{header->x(), header->y(), header->z()};
    auto rest = payload.subspan(sizeof(wire::LooseMovesHeader));
    if (!origin.is_valid() || rest.size() != header->count() * sizeof(wire::LooseMove)) {
        return std::nullopt;
    }
    std::vector<wire::LooseMove> moves;
    moves.reserve(header->count());
    for (; !rest.empty(); rest = rest.subspan(sizeof(wire::LooseMove))) {
        moves.push_back(*MovePayload::read_front(rest));
    }
    return VWLooseMovesPacket{header->server_tick(), origin, std::move(moves)};
}

void VWLooseMovesPacket::do_write(ByteBuffer& out) const {
    HeaderPayload::append({origin_.x, origin_.y, origin_.z, server_tick_,
                           static_cast<std::uint16_t>(moves_.size())},
                          out);
    for (const auto& move : moves_) {
        MovePayload::append(move, out);
    }
}

}  // namespace vw::packets
