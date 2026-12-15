#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Things/ThingAnim.hpp>

#include <optional>

namespace vw::packets {

/// Client notification that the player clicked/interacted with a placed object or one of its named parts.
class VWThingClickPacket : public IVWTcpPacket<VWThingClickPacket> {
public:
    static constexpr PacketId kId = PacketId::ThingClick;

    explicit VWThingClickPacket(things::ThingClick click) : click_(std::move(click)) {}

    [[nodiscard]] const things::ThingClick& click() const { return click_; }

private:
    friend class IVWPacket<VWThingClickPacket>;

    [[nodiscard]] static std::optional<VWThingClickPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    things::ThingClick click_;
};

}  // namespace vw::packets
