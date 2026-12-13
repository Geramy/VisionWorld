#pragma once

#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>
#include <VWShared/Packets/Movement/VWPosePacket.hpp>

#include <chrono>
#include <map>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace vw::voice {

/// How the player and their neighbours hold head and hands. Those close by get it more
/// often, and those far away, who would not see it, not at all.
class PoseExchange {
public:
    struct Heard {
        PlayerId from{};
        packets::VWPosePacket pose{0, {}};
        TimePoint arrived_at{};
    };
    using Distances = std::map<PlayerId, float>;

    /// The newest wins. `metres` tells how far away people are; nothing goes to those
    /// missing there. Only one thread may call this, and it never waits.
    void show(const packets::VWPosePacket& pose, Distances metres) {
        shown_.publish({pose, std::move(metres)});
    }
    /// All that came since the last call, oldest first. For one thread, which never waits.
    [[nodiscard]] std::vector<Heard> take();

    /// This and send_due() are for the thread that sends and receives.
    void hear(PlayerId from, const packets::VWPosePacket& pose, TimePoint now) {
        // A drawing thread that is this far behind would show nothing but old ones.
        static_cast<void>(heard_.post({from, pose, now}));
    }
    template <typename Send>
    void send_due(std::span<const net::Neighbour> neighbours, TimePoint now, Send&& send) {
        look(now);
        if (!pose_) {
            return;
        }
        for (const auto& neighbour : neighbours) {
            if (is_due(neighbour.player, now)) {
                send(neighbour.player, *pose_);
            }
        }
    }

    /// Empty for those who would not see it.
    [[nodiscard]] static std::optional<std::chrono::milliseconds> time_between(float metres);

private:
    struct Shown {
        packets::VWPosePacket pose{0, {}};
        Distances metres;
    };
    struct Sent {
        TimePoint next{};
        TimePoint last{};
        std::optional<avatar::TrackedBody> body;
    };

    void look(TimePoint now);
    [[nodiscard]] bool is_due(PlayerId player, TimePoint now);

    client::LatestValue<Shown> shown_;
    client::Mailbox<Heard, 128> heard_;

    /// The last one shown, until it is old.
    std::optional<packets::VWPosePacket> pose_;
    TimePoint shown_at_{};
    Distances metres_;
    std::map<PlayerId, Sent> sent_;
};

}  // namespace vw::voice
