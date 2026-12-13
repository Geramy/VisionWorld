#include <VWShared/Packets/Transport/VWWorldProofPacket.hpp>

#include <VWSchemas/transport/WorldProof_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <algorithm>

namespace vw::packets {

std::optional<VWWorldProofPacket> VWWorldProofPacket::do_parse(ByteView payload) {
    const auto wire = TablePayload<wire::WorldProof>::parse(payload);
    if (!wire) {
        return std::nullopt;
    }
    const auto* signature = wire->table().signature();
    const auto* certificate = wire->table().certificate();
    WorldProof proof;
    if (signature->size() != proof.signature.size() || certificate->size() == 0 ||
        certificate->size() > WorldProof::kMaxCertificateBytes) {
        return std::nullopt;
    }
    std::ranges::copy(*signature, proof.signature.begin());
    proof.certificate.assign(certificate->begin(), certificate->end());
    proof.protocol = wire->table().protocol();
    return VWWorldProofPacket{std::move(proof)};
}

void VWWorldProofPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto signature = builder.CreateVector(proof_.signature.data(), proof_.signature.size());
    const auto certificate = builder.CreateVector(
        reinterpret_cast<const std::uint8_t*>(proof_.certificate.data()),
        proof_.certificate.size());
    TablePayload<wire::WorldProof>::append(
        builder, wire::CreateWorldProof(builder, signature, certificate, proof_.protocol), out);
}

}  // namespace vw::packets
