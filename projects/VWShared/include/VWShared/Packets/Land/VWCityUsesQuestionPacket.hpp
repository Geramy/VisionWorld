#pragma once

#include <VWShared/Land/CityUses.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <optional>

namespace vw::packets {

/// A map wants to know which cities are free. A VWCityUsesPacket answers, unless the player
/// asks too often.
class VWCityUsesQuestionPacket : public IVWTcpPacket<VWCityUsesQuestionPacket> {
public:
    static constexpr PacketId kId = PacketId::CityUsesQuestion;

    /// The square must be valid.
    VWCityUsesQuestionPacket(std::uint32_t request, const land::CitySquare& square)
        : request_(request), square_(square) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const land::CitySquare& square() const { return square_; }

private:
    friend class IVWPacket<VWCityUsesQuestionPacket>;

    [[nodiscard]] static std::optional<VWCityUsesQuestionPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    land::CitySquare square_;
};

}  // namespace vw::packets
