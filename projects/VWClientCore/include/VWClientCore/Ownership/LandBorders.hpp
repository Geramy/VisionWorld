#pragma once

#include <VWClientCore/Ownership/AreaOutline.hpp>
#include <VWClientCore/Ownership/LandNews.hpp>
#include <VWClientCore/Ownership/OutlineWalk.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <algorithm>
#include <iterator>
#include <memory>
#include <span>
#include <vector>

namespace vw::client {

/// The borders of the land that the player asked about, on the ground.
class LandBorders {
public:
    using Steps = std::shared_ptr<const std::vector<OutlineWalk::Step>>;

    /// Of the whole city while nobody owns it, and of `pieces` of that city. Null where the
    /// borders are not known.
    template <typename Ground>
    [[nodiscard]] static Steps around(const LandNews& land,
                                      std::span<const land::TileSet> pieces, const Ground& ground,
                                      const Scene& scene) {
        if (land.facts.area && !land.city) {
            return nullptr;
        }
        auto lines = AreaOutline::of(land.city ? *land.city : land::CityPlan{}, land.facts.area);
        for (const auto& piece : pieces) {
            std::ranges::copy(AreaOutline::of(piece), std::back_inserter(lines));
        }
        return std::make_shared<const std::vector<OutlineWalk::Step>>(
            OutlineWalk::of(lines, land.facts.city, ground, scene));
    }

    /// The same borders in a scene that begins somewhere else. Null stays null.
    [[nodiscard]] static Steps carried(const Steps& steps, const SceneMove& move);
};

}  // namespace vw::client
