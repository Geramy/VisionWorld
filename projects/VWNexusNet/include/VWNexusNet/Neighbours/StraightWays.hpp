#pragma once

#include <VWNexusNet/Net/TunnelAddress.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <map>
#include <optional>
#include <utility>

namespace vw::nexus {

/// Knows to which players packets get through directly at this moment. The two devices greet
/// each other a few times a second. Only when both greetings arrive is there a way, so one
/// that breaks is noticed within a second.
class StraightWays {
public:
    using Greeting = std::array<std::byte, 2>;

    /// Who may come from now on. What is known about those who stay holds.
    void replace(const std::map<TunnelAddress, PlayerId>& players);

    /// Takes whatever arrived. Returns the frame and who sent it, and nothing for a greeting,
    /// for a stranger, and for who sends more than voice and movement need.
    [[nodiscard]] std::optional<std::pair<PlayerId, ByteView>> take(TunnelAddress from,
                                                                    ByteView datagram,
                                                                    TimePoint now);

    /// Nothing when no packet would get there.
    [[nodiscard]] std::optional<TunnelAddress> way_to(PlayerId player, TimePoint now) const;

    /// Calls `send(address, greeting)` for each greeting that is due.
    template <typename Send>
    void greet(TimePoint now, Send&& send) {
        for (auto& [address, way] : ways_) {
            if (now >= way.next_greeting) {
                way.next_greeting = now + kBetweenGreetings;
                send(address, Greeting{kGreeting, std::byte{is_recent(way.heard_at, now)}});
            }
        }
    }

private:
    /// No packet has this id.
    static constexpr std::byte kGreeting{0};
    static constexpr std::chrono::milliseconds kBetweenGreetings{250};
    static constexpr std::chrono::milliseconds kLostAfter{1'000};
    /// 50 voices and 30 poses a second, and as much again for those that come in a bunch.
    static constexpr std::size_t kFramesPerSecond = 160;

    struct Way {
        PlayerId player{};
        TimePoint next_greeting{};
        std::optional<TimePoint> heard_at{};
        /// When they last said that they hear this device.
        std::optional<TimePoint> was_heard_at{};
        TimePoint second_began{};
        std::size_t frames = 0;
    };

    [[nodiscard]] static bool is_recent(const std::optional<TimePoint>& moment, TimePoint now) {
        return moment && now - *moment < kLostAfter;
    }

    std::map<TunnelAddress, Way> ways_;
};

}  // namespace vw::nexus
