#pragma once

#include <VWShared/Avatar/TrackedBody.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// Holds head and hands as somebody might who has a headset on: they wave, point, talk with
/// their hands, look round and let their arms hang. For bots, and to try things out without
/// hands.
class ActedBody {
public:
    enum class Act : std::uint8_t { Rest, Wave, Talk, Point, LookRound, Bow };
    static constexpr std::size_t kActs = 6;

    /// They do one thing after the other, everybody in their own time.
    explicit ActedBody(std::uint64_t person);
    /// They do only this.
    ActedBody(std::uint64_t person, Act act);

    /// Nobody bows on the way to somewhere.
    void advance(float seconds, bool is_walking = false);

    [[nodiscard]] Act act() const { return act_; }
    /// `yaw` is which way they stand.
    [[nodiscard]] avatar::TrackedBody body(float yaw) const;

private:
    void choose(bool is_walking);
    /// What the left hand would do; `moment` goes on evenly.
    [[nodiscard]] std::optional<avatar::TrackedHand> wanted(bool is_left) const;
    void follow(std::optional<avatar::TrackedHand>& hand, bool is_left, float seconds) const;

    std::uint64_t person_;
    bool is_fixed_ = false;
    Act act_ = Act::Rest;
    std::uint32_t count_ = 0;
    float seconds_left_ = 0.0F;
    float moment_;
    float act_seconds_ = 0.0F;
    avatar::Vector3 eyes_;
    avatar::Rotation head_;
    std::optional<avatar::TrackedHand> left_;
    std::optional<avatar::TrackedHand> right_;
};

}  // namespace vw::client
