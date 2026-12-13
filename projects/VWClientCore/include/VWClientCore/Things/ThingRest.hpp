#pragma once

#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <functional>
#include <optional>

namespace vw::client {

/// What a thing lies on: the ground, or the top of another thing.
class ThingRest {
public:
    /// The height of the ground or the water above it there, in metres from the level of the
    /// sea. Null where it is unknown.
    using Ground = std::function<std::optional<float>(const wire::WorldPosition&)>;

    /// Closer than this to what is below, a thing lies on it.
    static constexpr float kNearMetres = 0.25F;

    /// Both must outlive this.
    ThingRest(const ThingsMoment& things, const Ground& ground)
        : things_(things), ground_(ground) {}

    /// The height of what is below `thing`, in the frame of its city. What reaches higher than its lower side, by more
    /// than kNearMetres, is beside it. Null where nobody knows the ground.
    [[nodiscard]] std::optional<float> below(const CityThing& thing) const;

    /// Whether it lies there, so not in the air and not half in the ground.
    [[nodiscard]] bool holds(const CityThing& thing) const;

    /// The same thing with its lower side on what is below it.
    [[nodiscard]] things::Thing settled(const CityThing& thing) const;

private:
    [[nodiscard]] std::optional<float> ground_below(const CityThing& thing) const;

    const ThingsMoment& things_;
    const Ground& ground_;
};

}  // namespace vw::client
