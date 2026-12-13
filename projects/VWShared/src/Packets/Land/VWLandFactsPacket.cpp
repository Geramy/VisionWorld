#include <VWShared/Packets/Land/VWLandFactsPacket.hpp>

#include <VWSchemas/land/LandFacts_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

namespace vw::packets {

std::optional<VWLandFactsPacket> VWLandFactsPacket::do_parse(ByteView payload) {
    const auto read = StructPayload<wire::LandFacts>::read_exact(payload);
    if (!read || read->state() > static_cast<std::uint8_t>(land::LandState::Closed) ||
        !LandWire::is_refusal(read->claim_refusal())) {
        return std::nullopt;
    }
    const auto tile = LandWire::read_tile(read->tile());
    const auto city = LandWire::read(read->city());
    if (!tile || !city) {
        return std::nullopt;
    }
    return VWLandFactsPacket{
        read->request(),
        {.city = *city,
         .tile = *tile,
         .area = read->area() == 0 ? std::nullopt : std::optional{AreaId{read->area()}},
         .state = land::LandState{read->state()},
         .actions = land::ActionSet::from_bits(read->actions()),
         .options = land::LandOptions::from_bits(read->options()),
         .claim_refusal = LandWire::read_refusal(read->claim_refusal())}};
}

void VWLandFactsPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::LandFacts>::append(
        {static_cast<std::uint64_t>(facts_.area.value_or(AreaId{})), LandWire::write(facts_.city),
         request_, LandWire::write(facts_.tile), facts_.options.bits(),
         static_cast<std::uint8_t>(facts_.state), facts_.actions.bits(),
         LandWire::write_refusal(facts_.claim_refusal)},
        out);
}

}  // namespace vw::packets
