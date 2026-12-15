#pragma once

#include <VWShared/Land/CityPlan.hpp>
#include <VWShared/Land/LandFacts.hpp>

#include <memory>
#include <string>

namespace vw::client {

/// What is known about a place that the player asked about.
struct LandNews {
    land::LandFacts facts{};
    /// Null for a city too far away for the server to tell who owns what there.
    std::shared_ptr<const land::CityPlan> city{};

    /// Whose land it is, such as "Land of Ann", in English.
    [[nodiscard]] std::string title() const;
    [[nodiscard]] std::string title_for_lemon(bool owner_is_blocked) const;
    /// Null for land without an owner, and where that is not known.
    [[nodiscard]] const land::CityPlan::Owner* owner() const;
};

}  // namespace vw::client
