#pragma once

#include <VWClientCore/Ownership/AreaOutline.hpp>
#include <VWClientCore/Ownership/LandNews.hpp>
#include <VWClientCore/Ownership/OutlineWalk.hpp>

#include <memory>
#include <vector>

namespace vw::client {

/// The borders of the land that the player asked about, on the ground.
class LandBorders {
public:
    using Steps = std::shared_ptr<const std::vector<OutlineWalk::Step>>;

    /// Of the whole city while nobody owns it. Null where the borders are not known.
    template <typename Ground>
    [[nodiscard]] static Steps around(const LandNews& land, const Ground& ground,
                                      const wire::WorldPosition& origin) {
        if (land.facts.area && !land.city) {
            return nullptr;
        }
        const auto lines = AreaOutline::of(land.city ? *land.city : land::CityPlan{}, land.facts.area);
        return std::make_shared<const std::vector<OutlineWalk::Step>>(
            OutlineWalk::of(lines, land.facts.city, ground, origin));
    }
};

}  // namespace vw::client
