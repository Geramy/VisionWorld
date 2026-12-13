#pragma once

#include <VWShared/Land/CityPlan.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <memory>
#include <utility>

namespace vw::packets {

/// Who owns what in a city near the player. It comes for every city within
/// CityPlan::kToldWithinMetres, and again whenever something changes there. Copies share the plan.
class VWCityPacket : public IVWTcpPacket<VWCityPacket> {
public:
    static constexpr PacketId kId = PacketId::City;
    /// Names of owners beyond this are left out, so that every city fits.
    static constexpr std::size_t kMaxNameBytes = std::size_t{20} * 1024;

    explicit VWCityPacket(std::shared_ptr<const land::CityPlan> plan) : plan_(std::move(plan)) {}

    [[nodiscard]] const std::shared_ptr<const land::CityPlan>& plan() const { return plan_; }

private:
    friend class IVWPacket<VWCityPacket>;

    [[nodiscard]] static std::optional<VWCityPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::shared_ptr<const land::CityPlan> plan_;
};

}  // namespace vw::packets
