#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <cstddef>

namespace vw::net {

/// A packet of any size, for pushing a transport to its limits.
template <template <typename> typename Base>
class BlobPacket : public Base<BlobPacket<Base>> {
public:
    static constexpr packets::PacketId kId{0xFF};

    explicit BlobPacket(std::size_t frame_size) : payload_(frame_size - 1) {
        for (std::size_t i = 0; i < payload_.size(); ++i) {
            payload_[i] = static_cast<std::byte>(i * 31 / 7);
        }
    }

private:
    friend class packets::IVWPacket<BlobPacket>;

    [[nodiscard]] static std::optional<BlobPacket> do_parse(ByteView payload) {
        return BlobPacket{payload.size() + 1};
    }
    void do_write(ByteBuffer& out) const {
        out.insert(out.end(), payload_.begin(), payload_.end());
    }

    ByteBuffer payload_;
};

using TcpBlob = BlobPacket<packets::IVWTcpPacket>;
using UdpBlob = BlobPacket<packets::IVWUdpPacket>;

}  // namespace vw::net
