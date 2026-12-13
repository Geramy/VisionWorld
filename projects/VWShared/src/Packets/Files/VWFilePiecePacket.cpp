#include <VWShared/Packets/Files/VWFilePiecePacket.hpp>

#include "HashOf.hpp"

#include <VWSchemas/files/Files_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <utility>

namespace vw::packets {

VWFilePiecePacket::VWFilePiecePacket(const Sha256::Digest& hash, std::uint32_t from, ByteBuffer bytes)
    : hash_(hash), from_(from), bytes_(std::move(bytes)) {}

VWFilePiecePacket VWFilePiecePacket::of(const Sha256::Digest& hash, ByteView file, std::uint32_t from) {
    const auto rest = file.subspan(std::min<std::size_t>(from, file.size()));
    const auto piece = rest.first(std::min(rest.size(), kMaxBytes));
    return {hash, from, {piece.begin(), piece.end()}};
}

std::optional<VWFilePiecePacket> VWFilePiecePacket::do_parse(ByteView payload) {
    const auto header = StructPayload<wire::FilePieceHeader>::read_front(payload);
    if (!header) {
        return std::nullopt;
    }
    const auto bytes = payload.subspan(sizeof(wire::FilePieceHeader));
    if (bytes.empty() || bytes.size() > kMaxBytes) {
        return std::nullopt;
    }
    return VWFilePiecePacket{hash_of(*header), header->from(), {bytes.begin(), bytes.end()}};
}

void VWFilePiecePacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::FilePieceHeader>::append({hash_, from_}, out);
    out.insert(out.end(), bytes_.begin(), bytes_.end());
}

}  // namespace vw::packets
