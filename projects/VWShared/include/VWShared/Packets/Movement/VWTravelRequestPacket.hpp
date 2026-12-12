#pragma once

#include <VWSchemas/movement/Travel_generated.h>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <optional>

namespace vw::packets {

/// A player asks to go to a far place or person at once. They send no moves until the
/// server has answered with a VWTravelAnswerPacket.
class VWTravelRequestPacket : public IVWTcpPacket<VWTravelRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::TravelRequest;

    /// `last_sequence` is that of the last move sent.
    [[nodiscard]] static VWTravelRequestPacket to_place(std::uint32_t request,
                                                        std::uint32_t last_sequence,
                                                        const wire::WorldPosition& place) {
        return VWTravelRequestPacket{{0, request, last_sequence, place}};
    }
    [[nodiscard]] static VWTravelRequestPacket to_person(std::uint32_t request,
                                                         std::uint32_t last_sequence,
                                                         PlayerId person) {
        return VWTravelRequestPacket{
            {static_cast<std::uint64_t>(person), request, last_sequence, {}}};
    }

    [[nodiscard]] std::uint32_t request() const { return travel_.request(); }
    [[nodiscard]] std::uint32_t last_sequence() const { return travel_.last_sequence(); }
    /// Empty for a place.
    [[nodiscard]] std::optional<PlayerId> person() const {
        return travel_.player_id() == 0 ? std::nullopt
                                        : std::optional{PlayerId{travel_.player_id()}};
    }
    [[nodiscard]] const wire::WorldPosition& place() const { return travel_.place(); }

private:
    friend class IVWPacket<VWTravelRequestPacket>;

    explicit VWTravelRequestPacket(const wire::TravelRequest& travel) : travel_(travel) {}

    [[nodiscard]] static std::optional<VWTravelRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    wire::TravelRequest travel_;
};

}  // namespace vw::packets
