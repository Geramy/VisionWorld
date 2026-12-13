#pragma once

#include <VWServer/Ownership/CityPlans.hpp>
#include <VWServer/Ownership/SecondAsk.hpp>
#include <VWServer/Things/ThingView.hpp>
#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Land/OwnArea.hpp>
#include <VWShared/Land/OwnGroup.hpp>
#include <VWShared/Packets/Land/VWLandRightsPacket.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::server {

/// Someone in the world, and what they were told about land.
struct LandVisitor {
    /// Nobody for a guest, who did not prove who they are.
    PersonId person{};
    std::optional<DeviceKey> device{};

    /// The cities around them.
    std::array<CityPlans::Told, 9> cities{};
    std::optional<packets::VWLandRightsPacket> rights{};

    /// How many changes there had been when these were looked up.
    std::optional<std::uint64_t> own_land_at{};
    std::optional<std::vector<land::OwnArea>> own_land{};
    std::optional<std::vector<land::OwnGroup>> own_groups{};

    /// When they have to be off the land that does not let them in.
    std::optional<TimePoint> leaves_by{};
    /// When they may hear again that they cannot enter.
    TimePoint next_refusal_at{};

    SecondAsk letting_go{};

    /// They asked to be removed. Their app goes by itself once it hears that it is done.
    std::optional<TimePoint> removed_and_gone_by{};

    ThingView things{};
};

}  // namespace vw::server
