#pragma once

#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/Loose/ThingMotion.hpp>
#include <VWClientCore/Timing/RecentMinimum.hpp>
#include <VWPhysics/Bodies/BodyView.hpp>
#include <VWShared/Packets/Objects/VWLooseMovesPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseNewsPacket.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Turns what the server tells of the loose things around into smooth movement. It does for
/// things what AvatarMotion does for people.
class LooseView {
public:
    void hear(const packets::VWLooseNewsPacket& packet);
    void hear(const packets::VWLooseMovesPacket& packet);

    /// Moves everything on by the time since the last frame.
    void advance(float seconds);

    /// As the server last told it. Empty for what is not known.
    [[nodiscard]] std::optional<ThingPath::Moment> last_word(physics::BodyId thing) const;
    [[nodiscard]] std::optional<PlayerId> holder_of(physics::BodyId thing) const;
    /// Since when, in seconds of the server's time, nobody has the thing any more. Empty for
    /// one that somebody has, and for one of which nobody let go yet.
    [[nodiscard]] std::optional<double> free_since(physics::BodyId thing) const;
    /// The thing goes on from where somebody else has shown it until now.
    void take_over(physics::BodyId thing, const ThingPath::Moment& shown);

    /// In the order of their numbers.
    [[nodiscard]] std::span<const ShownThing> things() const { return shown_; }

private:
    struct Known {
        physics::KindId kind{};
        ThingMotion motion;
    };

    void hear(const physics::BodyView& view, double at);
    /// Seconds of the server's time, from the first tick that this visit heard of.
    [[nodiscard]] double take_time(std::uint32_t tick);
    [[nodiscard]] double server_now() const { return now_ - lag_.value(); }

    std::optional<std::uint32_t> first_tick_;
    /// Seconds that were shown since then, and how far the server's fastest news lies
    /// behind them.
    double now_ = 0.0;
    RecentMinimum lag_;
    std::map<physics::BodyId, Known> known_;
    /// Who has what, also of things that are not known yet.
    std::map<physics::BodyId, PlayerId> holders_;
    std::map<physics::BodyId, double> free_since_;
    std::vector<ShownThing> shown_;
};

}  // namespace vw::client
