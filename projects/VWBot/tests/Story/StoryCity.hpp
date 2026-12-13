#pragma once

#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/CityGrid.hpp>

#include <cstdint>

namespace vw::bot {

/// The city that the stories are about.
struct StoryCity {
    /// Where someone who arrived at the start of the world would found it, or where they did:
    /// so many cities to the east and to the south of one with the start in it.
    template <typename Transport>
    [[nodiscard]] static land::CityPlace of(const client::WorldClient<Transport>& founder,
                                            std::int32_t east = 0, std::int32_t south = 2) {
        const auto& own = founder.known_land().own_land();
        if (own && !own->empty()) {
            return own->front().place;
        }
        return land::CityGrid{land::CityPlace::facing_north(founder.own()->position())}.at(east, south);
    }
};

}  // namespace vw::bot
