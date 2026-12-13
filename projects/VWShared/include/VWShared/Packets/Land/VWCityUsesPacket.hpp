#pragma once

#include <VWShared/Land/CityUses.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace vw::packets {

/// What the server says to a VWCityUsesQuestionPacket. It is the same for everyone.
class VWCityUsesPacket : public IVWTcpPacket<VWCityUsesPacket> {
public:
    static constexpr PacketId kId = PacketId::CityUses;

    /// Never null.
    using Uses = std::shared_ptr<const land::CityUses>;

    VWCityUsesPacket(std::uint32_t request, Uses uses)
        : request_(request), uses_(std::move(uses)) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const Uses& uses() const { return uses_; }

private:
    friend class IVWPacket<VWCityUsesPacket>;

    [[nodiscard]] static std::optional<VWCityUsesPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    Uses uses_;
};

}  // namespace vw::packets
