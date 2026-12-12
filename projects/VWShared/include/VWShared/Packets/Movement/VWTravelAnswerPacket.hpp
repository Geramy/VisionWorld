#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// Values are part of the protocol: never reuse or renumber one.
enum class TravelResult : std::uint8_t {
    /// The player stands at the new place already.
    Granted = 0,
    /// They travelled a moment ago, or ask too often.
    TooSoon = 1,
    /// Too steep, under water or too crowded.
    NowhereToStand = 2,
    /// The land does not let them in.
    NotAllowed = 3,
    /// The person has left or is not near enough to be seen.
    PersonNotHere = 4,
};

/// What the server says to a VWTravelRequestPacket. Every request gets one answer.
class VWTravelAnswerPacket : public IVWTcpPacket<VWTravelAnswerPacket> {
public:
    static constexpr PacketId kId = PacketId::TravelAnswer;

    /// `position` is where the player stands after it.
    VWTravelAnswerPacket(std::uint32_t request, TravelResult result,
                         const wire::WorldPosition& position)
        : request_(request), result_(result), position_(position) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] TravelResult result() const { return result_; }
    [[nodiscard]] const wire::WorldPosition& position() const { return position_; }

private:
    friend class IVWPacket<VWTravelAnswerPacket>;

    [[nodiscard]] static std::optional<VWTravelAnswerPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    TravelResult result_;
    wire::WorldPosition position_;
};

}  // namespace vw::packets
