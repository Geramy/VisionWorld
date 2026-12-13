#include <VWShared/Packets/Land/VWCityUsesPacket.hpp>

#include <VWSchemas/land/CityUses_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

#include <algorithm>
#include <array>

namespace vw::packets {

std::optional<VWCityUsesPacket> VWCityUsesPacket::do_parse(ByteView payload) {
    const auto read = StructPayload<wire::CityUses>::read_exact(payload);
    if (!read) {
        return std::nullopt;
    }
    auto uses = std::make_shared<land::CityUses>();
    uses->square = {LandWire::read(read->corner())};
    const auto makes_sense = [](std::uint8_t use) {
        return use <= static_cast<std::uint8_t>(land::CityUse::KeptForAll);
    };
    if (!uses->square.is_valid() || !std::ranges::all_of(*read->uses(), makes_sense)) {
        return std::nullopt;
    }
    std::ranges::transform(*read->uses(), uses->uses.begin(),
                           [](std::uint8_t use) { return land::CityUse{use}; });
    return VWCityUsesPacket{read->request(), std::move(uses)};
}

void VWCityUsesPacket::do_write(ByteBuffer& out) const {
    std::array<std::uint8_t, land::CitySquare::kCount> written{};
    std::ranges::transform(uses_->uses, written.begin(),
                           [](land::CityUse use) { return static_cast<std::uint8_t>(use); });
    StructPayload<wire::CityUses>::append({request_, LandWire::write(uses_->square.corner),
                                           flatbuffers::make_span(std::as_const(written))},
                                          out);
}

}  // namespace vw::packets
