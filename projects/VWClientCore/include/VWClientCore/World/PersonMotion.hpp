#pragma once

#include <VWClientCore/Timing/PlayOut.hpp>
#include <VWClientCore/World/FadingError.hpp>
#include <VWClientCore/World/PersonPath.hpp>

namespace vw::client {

/// Shows one person walking evenly, however unevenly the news of them comes, slightly in the
/// past; see PlayOut.
class PersonMotion {
public:
    /// Takes in where they were. `server_now` is the server's time in seconds, as the
    /// fastest news tells it.
    void hear(const PersonPath::Spot& spot, double server_now);

    void carry(const SceneMove& move) { path_.carry(move); }

    /// Moves on by one frame.
    void advance(float seconds, double server_now);

    [[nodiscard]] bool is_empty() const { return path_.is_empty(); }
    [[nodiscard]] avatar::Vector3 place() const { return path_.place_at(play_out_.shown_at()) + error_.metres(); }
    [[nodiscard]] float yaw() const { return path_.yaw_at(play_out_.shown_at()); }
    [[nodiscard]] float scale() const { return path_.scale_at(play_out_.shown_at()); }

    /// Seconds from the moment that is shown to the server's present.
    [[nodiscard]] double delay(double server_now) const { return server_now - play_out_.shown_at(); }
    /// True while they go on without news, or stand for want of it.
    [[nodiscard]] bool is_guessing() const { return play_out_.shown_at() > path_.newest(); }

    /// How fast they really went at the moment that is shown, whatever was guessed before.
    [[nodiscard]] avatar::Vector3 path_speed() const;

private:
    PersonPath path_;
    PlayOut play_out_;
    FadingError error_;
};

}  // namespace vw::client
