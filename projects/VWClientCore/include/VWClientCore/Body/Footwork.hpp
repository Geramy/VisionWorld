#pragma once

#include <VWClientCore/Body/BodyPlace.hpp>
#include <VWClientCore/Body/BodyShape.hpp>
#include <VWClientCore/Body/FootStep.hpp>
#include <VWClientCore/Body/Gait.hpp>

#include <array>

namespace vw::client {

/// Decides when which foot goes where. A foot on the ground never slides: the steps
/// follow the way that the body really takes, also sideways, backwards, around bends
/// and when someone only turns on the spot.
class Footwork {
public:
    using Feet = std::array<FootStep::Moment, 2>;

    /// `person` picks small habits, so that a crowd is not in step.
    Footwork(const BodyShape& shape, std::uint64_t person);

    void take_shape(const BodyShape& shape);

    /// Both feet under the body at once, as after a jump through the world.
    void stand_at(const BodyPlace& place);

    void carry(const SceneMove& move) {
        for (std::size_t foot = 0; foot < steps_.size(); ++foot) {
            steps_[foot].carry(move);
            feet_[foot].print.place = move(feet_[foot].print.place);
        }
    }

    /// `velocity` is in metres of the world a second.
    void advance(const BodyPlace& place, const avatar::Vector3& velocity, const Gait& gait,
                 float seconds);

    /// The left and the right foot.
    [[nodiscard]] const Feet& feet() const { return feet_; }

    /// From 0 to 1 over two steps. The left foot comes down at 0.
    [[nodiscard]] float phase() const { return phase_; }

private:
    void walk(const BodyPlace& place, const avatar::Vector3& velocity, const Gait& gait,
              float seconds);
    /// How much later in its step a foot on the ground is than the phase says. Whoever
    /// starts to walk has their feet below them and not in front.
    [[nodiscard]] float catch_up(const BodyPlace& place, const avatar::Vector3& velocity,
                                 const Gait& gait) const;
    void shift_feet(const BodyPlace& place, float seconds);
    void hold_feet(const BodyPlace& place, const avatar::Vector3& velocity, const Gait& gait, float seconds);
    /// Where a foot belongs below a body that stands.
    [[nodiscard]] FootStep::Print home(const BodyPlace& place, std::size_t foot, float width) const;
    [[nodiscard]] float phase_of(std::size_t foot) const;

    std::array<avatar::Vector3, 2> under_hips_;
    std::array<FootStep, 2> steps_;
    Feet feet_{};
    float habit_;
    float phase_ = 0.0F;
    bool is_walking_ = false;
};

}  // namespace vw::client
