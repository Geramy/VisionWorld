#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWShared/Globe/Place.hpp>

#include <cstddef>
#include <vector>

namespace vw::client {

/// The way a loose thing went, through the moments at which the server told of it. It goes
/// with the speed and the spin that were told, so what flies goes along its curve and what
/// rolls turns as far as it rolls.
class ThingPath {
public:
    /// Past the newest moment it goes on for so long and then stands.
    static constexpr double kGuessSeconds = 0.15;

    struct Moment {
        /// Seconds of the server's time.
        double at = 0.0;
        globe::Place place;
        physics::Turn turn;
        /// Metres and radians per second.
        physics::Real3 speed{};
        physics::Real3 spin{};
        bool is_at_rest = false;
    };

    /// Also a late one that fills a gap. False for one that is known already.
    bool add(const Moment& moment);
    /// Drops what lies before the moment at `at` and the one before that.
    void forget_before(double at);

    [[nodiscard]] bool is_empty() const { return moments_.empty(); }
    [[nodiscard]] const Moment& newest() const { return moments_.back(); }
    /// Seconds between the newest moment and the one before. 0 with only one.
    [[nodiscard]] double newest_gap() const;
    /// Not for an empty path.
    [[nodiscard]] Moment moment_at(double at) const;

private:
    static constexpr std::size_t kMostMoments = 64;

    std::vector<Moment> moments_;
};

}  // namespace vw::client
