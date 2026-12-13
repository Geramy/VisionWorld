#include <VWShared/Packets/Files/VWFileOfferPacket.hpp>

#include "HashOf.hpp"

#include <VWSchemas/files/Files_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWFileOfferPacket> VWFileOfferPacket::do_parse(ByteView payload) {
    const auto read = StructPayload<wire::FileOffer>::read_exact(payload);
    if (!read || read->kind() > static_cast<std::uint32_t>(files::kLastFileKind)) {
        return std::nullopt;
    }
    return VWFileOfferPacket{hash_of(*read), read->size(), static_cast<files::FileKind>(read->kind())};
}

void VWFileOfferPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::FileOffer>::append({hash_, size_, static_cast<std::uint32_t>(kind_)}, out);
}

}  // namespace vw::packets
