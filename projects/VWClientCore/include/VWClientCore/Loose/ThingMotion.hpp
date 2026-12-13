#pragma once

#include <VWClientCore/Loose/ThingPath.hpp>
#include <VWClientCore/Timing/PlayOut.hpp>
#include <VWClientCore/World/FadingError.hpp>

namespace vw::client {

/// Shows one loose thing moving evenly, however unevenly the news of it comes, slightly in the
/// past; see PlayOut. It does for things what PersonMotion does for people.
class ThingMotion {
public:
    /// `server_now` is the server's time in seconds, as the fastest news tells it.
    void hear(const ThingPath::Moment& moment, double server_now);
    /// Moves on by one frame.
    void advance(float seconds, double server_now);
    /// Goes on from where somebody else has shown it until now, without a jump.
    void take_over(const ThingPath::Moment& shown);

    [[nodiscard]] bool is_empty() const { return path_.is_empty(); }
    [[nodiscard]] ThingPath::Moment shown() const;
    /// Not before the first news.
    [[nodiscard]] const ThingPath::Moment& last_word() const { return path_.newest(); }

private:
    void keep_shown(const ThingPath::Moment& before);

    ThingPath path_;
    PlayOut play_out_;
    FadingError error_;
};

}  // namespace vw::client
