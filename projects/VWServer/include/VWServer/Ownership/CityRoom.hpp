#pragma once

#include <VWLand/Areas/LandMap.hpp>
#include <VWShared/Land/CityPlacing.hpp>

#include <optional>

namespace vw::server {

/// Where there is room for new cities. One square belongs to all, and nobody can have it.
class CityRoom {
public:
    /// `land` must outlive this.
    CityRoom(const land::LandMap& land, const land::CityPlace& kept_for_all)
        : land_(land), kept_(kept_for_all) {}

    [[nodiscard]] const land::CityPlace& kept_for_all() const { return kept_; }
    [[nodiscard]] bool is_kept(const land::CityPlace& place) const {
        return land::CityPlacing::overlap(place, kept_);
    }

    /// The square around free ground that somebody there can have, see land::CityPlacing.
    [[nodiscard]] std::optional<land::CityPlace> offer(const wire::WorldPosition& place) const {
        auto others = land_.places_near(place);
        others.push_back(kept_);
        return land::CityPlacing::offer(place, others);
    }

private:
    const land::LandMap& land_;
    land::CityPlace kept_;
};

}  // namespace vw::server
