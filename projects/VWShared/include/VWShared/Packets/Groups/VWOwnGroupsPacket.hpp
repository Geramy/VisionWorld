#pragma once

#include <VWShared/Land/OwnGroup.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace vw::packets {

/// The groups that the player is in or is invited to. It comes when they enter, and
/// again in full whenever that changes.
class VWOwnGroupsPacket : public IVWTcpPacket<VWOwnGroupsPacket> {
public:
    static constexpr PacketId kId = PacketId::OwnGroups;
    static constexpr std::size_t kMaxGroups = 256;

    /// Those beyond the limit are left out.
    explicit VWOwnGroupsPacket(std::vector<land::OwnGroup> groups) : groups_(std::move(groups)) {
        groups_.resize(std::min(groups_.size(), kMaxGroups));
    }

    [[nodiscard]] const std::vector<land::OwnGroup>& groups() const { return groups_; }

private:
    friend class IVWPacket<VWOwnGroupsPacket>;

    [[nodiscard]] static std::optional<VWOwnGroupsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::vector<land::OwnGroup> groups_;
};

}  // namespace vw::packets
