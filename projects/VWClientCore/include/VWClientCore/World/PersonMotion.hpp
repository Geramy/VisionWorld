#pragma once

#include <VWClientCore/Timing/RecentMinimum.hpp>
#include <VWClientCore/World/FadingError.hpp>
#include <VWClientCore/World/PersonPath.hpp>

namespace vw::client {

/// Shows one person walking evenly, however unevenly the news of them comes. They are
/// shown slightly in the past: as little as their own news allows, so that there is nearly
/// always a later place to walk towards.
class PersonMotion {
public:
    /// Takes in where they were. `server_now` is the server's time in seconds, as the
    /// fastest news tells it.
    void hear(const PersonPath::Spot& spot, double server_now);

    /// Moves on by one frame.
    void advance(float seconds, double server_now);

    [[nodiscard]] bool is_empty() const { return path_.is_empty(); }
    [[nodiscard]] avatar::Vector3 place() const { return path_.place_at(shown_at_) + error_.metres(); }
    [[nodiscard]] float yaw() const { return path_.yaw_at(shown_at_); }
    [[nodiscard]] float scale() const { return path_.scale_at(shown_at_); }

    /// Seconds from the moment that is shown to the server's present.
    [[nodiscard]] double delay(double server_now) const { return server_now - shown_at_; }
    /// True while they go on without news, or stand for want of it.
    [[nodiscard]] bool is_guessing() const { return shown_at_ > path_.newest(); }

private:
    void learn_delay(double server_now);
    [[nodiscard]] double wanted_delay() const;
    /// Of the path alone, at the moment that is shown.
    [[nodiscard]] avatar::Vector3 path_speed() const;

    PersonPath path_;
    /// The moment of the server's time that is shown.
    double shown_at_ = 0.0;
    /// Usual seconds between two places, and minus the longest delay that was needed
    /// lately.
    double usual_gap_ = 0.0;
    RecentMinimum needed_;
    FadingError error_;
};

}  // namespace vw::client
