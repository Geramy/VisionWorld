#include <VWShared/Packets/Neighbours/VWIntroductionsPacket.hpp>

#include <VWSchemas/neighbours/Introductions_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <algorithm>

namespace vw::packets {

std::optional<VWIntroductionsPacket> VWIntroductionsPacket::do_parse(ByteView payload) {
    const auto wire = TablePayload<wire::Introductions>::parse(payload);
    if (!wire) {
        return std::nullopt;
    }
    const auto* signed_by = wire->table().signature();
    const auto* letter = wire->table().letter();
    Signature signature;
    if (signed_by->size() != signature.size() || letter->size() == 0 ||
        letter->size() > kMaxLetterBytes) {
        return std::nullopt;
    }
    std::ranges::copy(*signed_by, signature.begin());
    const auto* bytes = reinterpret_cast<const std::byte*>(letter->data());
    return VWIntroductionsPacket{{bytes, bytes + letter->size()}, signature};
}

void VWIntroductionsPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto letter = builder.CreateVector(
        reinterpret_cast<const std::uint8_t*>(letter_.data()), letter_.size());
    const auto signature = builder.CreateVector(signature_.data(), signature_.size());
    TablePayload<wire::Introductions>::append(
        builder, wire::CreateIntroductions(builder, letter, signature), out);
}

}  // namespace vw::packets
