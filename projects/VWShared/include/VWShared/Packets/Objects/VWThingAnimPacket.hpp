#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Things/ThingAnim.hpp>

#include <optional>

namespace vw::packets {

/// Server broadcast of a placed object's active part animations, overrides, and part solidity mask.
class VWThingAnimPacket : public IVWTcpPacket<VWThingAnimPacket> {
public:
    static constexpr PacketId kId = PacketId::ThingAnim;

    explicit VWThingAnimPacket(things::ThingAnimState state) : state_(std::move(state)) {}

    [[nodiscard]] const things::ThingAnimState& state() const { return state_; }

private:
    friend class IVWPacket<VWThingAnimPacket>;

    [[nodiscard]] static std::optional<VWThingAnimPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    things::ThingAnimState state_;
};

}  // namespace vw::packets
