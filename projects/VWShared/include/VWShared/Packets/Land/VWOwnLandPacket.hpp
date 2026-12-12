#pragma once

#include <VWShared/Land/OwnArea.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <utility>
#include <vector>

namespace vw::packets {

/// All land of a player and of the groups they are in, wherever it is. It comes when
/// they enter and again whenever some of it changes, in one or more parts.
class VWOwnLandPacket : public IVWTcpPacket<VWOwnLandPacket> {
public:
    static constexpr PacketId kId = PacketId::OwnLand;
    static constexpr std::size_t kMaxAreasPerPart = 100;

    /// Everything, cut into parts that fit into a packet. At least one.
    [[nodiscard]] static std::vector<VWOwnLandPacket> parts_of(
        const std::vector<land::OwnArea>& areas);

    /// What was known before is no longer true.
    [[nodiscard]] bool is_first() const { return is_first_; }
    /// Now everything is there.
    [[nodiscard]] bool is_last() const { return is_last_; }
    [[nodiscard]] const std::vector<land::OwnArea>& areas() const { return areas_; }

private:
    friend class IVWPacket<VWOwnLandPacket>;

    VWOwnLandPacket(bool is_first, bool is_last, std::vector<land::OwnArea> areas)
        : is_first_(is_first), is_last_(is_last), areas_(std::move(areas)) {}

    [[nodiscard]] static std::optional<VWOwnLandPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    bool is_first_;
    bool is_last_;
    std::vector<land::OwnArea> areas_;
};

}  // namespace vw::packets
