#pragma once

#include <VWShared/Core/WorldPosition.hpp>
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

    /// Not more than land::CityUses::kMostMetres.
    VWCityUsesQuestionPacket(std::uint32_t request, const wire::WorldPosition& around,
                             std::uint32_t metres)
        : request_(request), around_(around), metres_(metres) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const wire::WorldPosition& around() const { return around_; }
    [[nodiscard]] std::uint32_t metres() const { return metres_; }

private:
    friend class IVWPacket<VWCityUsesQuestionPacket>;

    [[nodiscard]] static std::optional<VWCityUsesQuestionPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    wire::WorldPosition around_;
    std::uint32_t metres_;
};

}  // namespace vw::packets
