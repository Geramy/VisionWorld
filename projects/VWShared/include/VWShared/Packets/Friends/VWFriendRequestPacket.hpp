#pragma once

#include <VWShared/Friends/FriendRequest.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <utility>

namespace vw::packets {

/// A player wants to do something about a friend. The server answers every request with
/// one VWLandAnswerPacket, after the change is stored.
class VWFriendRequestPacket : public IVWTcpPacket<VWFriendRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::FriendRequest;

    VWFriendRequestPacket(std::uint32_t request, land::FriendRequest deed)
        : request_(request), deed_(std::move(deed)) {}

    /// Comes back in the answer. All requests of a player share one count.
    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const land::FriendRequest& deed() const { return deed_; }

private:
    friend class IVWPacket<VWFriendRequestPacket>;

    [[nodiscard]] static std::optional<VWFriendRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    land::FriendRequest deed_;
};

}  // namespace vw::packets
