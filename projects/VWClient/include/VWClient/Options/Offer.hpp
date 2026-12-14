#pragma once

#include <VWClient/Options/OptionsScene.hpp>
#include <VWClientCore/Map/HeldPlace.hpp>
#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Options/Target.hpp>
#include <VWClientCore/Waypoints/HeldWaypoint.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace vw::client {

/// What a pinch began on, and what can be done there.
struct Offer {
    /// Finds what the eyes saw when the pinch began. Empty when holding it means to walk.
    [[nodiscard]] static Offer of(const Pinch& pinch, const OptionsScene& scene,
                                  const OptionList& options);
    /// Finds the nearby thing that a controller points to, using the same targeting rules.
    [[nodiscard]] static Offer of(const Ray& look, const OptionsScene& scene,
                                  const OptionList& options, PinchUse use = PinchUse::Either);
    /// For a place that the player held on a map.
    [[nodiscard]] static Offer of(const HeldPlace& held, const OptionsScene& scene,
                                  const OptionList& options);
    /// For a place whose sign they pinched.
    [[nodiscard]] static Offer of(const HeldWaypoint& held, const OptionsScene& scene,
                                  const OptionList& options);

    [[nodiscard]] bool is_worth_showing() const { return !options.empty() || target.land; }

    std::uint32_t pinch = 0;
    /// From the eyes to the thing, and how far in front of them it is seen.
    Ray look;
    float metres = 0.0F;
    Target target;
    std::vector<Option> options;
    /// The option whose steps these are. Empty for the first list.
    std::string step;
    /// What to know before choosing one of them. Mostly empty.
    std::string note{};
};

}  // namespace vw::client
