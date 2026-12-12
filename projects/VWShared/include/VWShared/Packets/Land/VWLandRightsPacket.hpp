#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/ActionSet.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <optional>

namespace vw::packets {

/// What the player may do on the land where they stand. It comes when that changes.
class VWLandRightsPacket : public IVWTcpPacket<VWLandRightsPacket> {
public:
    static constexpr PacketId kId = PacketId::LandRights;

    VWLandRightsPacket(std::optional<AreaId> area, land::ActionSet actions)
        : area_(area), actions_(actions) {}

    /// Empty when nobody has claimed the land.
    [[nodiscard]] std::optional<AreaId> area() const { return area_; }
    [[nodiscard]] land::ActionSet actions() const { return actions_; }
    [[nodiscard]] bool operator==(const VWLandRightsPacket& other) const {
        return area_ == other.area_ && actions_ == other.actions_;
    }

private:
    friend class IVWPacket<VWLandRightsPacket>;

    [[nodiscard]] static std::optional<VWLandRightsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::optional<AreaId> area_;
    land::ActionSet actions_;
};

}  // namespace vw::packets
