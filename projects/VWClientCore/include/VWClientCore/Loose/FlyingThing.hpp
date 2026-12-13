#pragma once

#include <VWClientCore/Loose/ThingPath.hpp>
#include <VWClientCore/World/FadingError.hpp>
#include <VWPhysics/Bodies/BodyView.hpp>

#include <cstddef>
#include <optional>
#include <vector>

namespace vw::client {

/// A thing that this player has just thrown or put down. The device shows at once how it
/// goes on, and the server's word about the same moments, which comes later, corrects it.
class FlyingThing {
public:
    /// How many steps the device goes on by itself at most.
    static constexpr std::size_t kMostSteps = 120;

    struct Correction {
        physics::Real3 metres{};
        physics::Real3 metres_per_second{};
    };

    /// `shown` is how it was drawn when the hand opened.
    explicit FlyingThing(const ThingPath::Moment& shown) : shown_(shown) {}

    /// After each step of the world, the one in which the hand opens included.
    void went_on(const physics::BodyView& view);
    /// The server had the thing like this so many steps after the hand had opened. Returns by
    /// how much the thing in the world is to be put right, empty when it is right already.
    [[nodiscard]] std::optional<Correction> compare(const ThingPath::Moment& word, int steps_after);

    /// Moves on by one frame. `share` of the way from the last step to the next one is over.
    void advance(float seconds, float share);

    [[nodiscard]] const ThingPath::Moment& shown() const { return shown_; }
    [[nodiscard]] std::size_t steps() const { return went_.size(); }
    [[nodiscard]] bool is_at_rest() const { return !went_.empty() && went_.back().is_at_rest; }

private:
    /// Between the last two steps. What it shows lies one step in the past.
    [[nodiscard]] ThingPath::Moment path_at(float share) const;
    void keep_shown();

    std::vector<ThingPath::Moment> went_;
    ThingPath::Moment shown_;
    FadingError error_;
    float share_ = 0.0F;
};

}  // namespace vw::client
